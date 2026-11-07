#include "maby_ring.h"
#include "maby_mem.h"
#include "shm_orga.h"

#include <string.h>

static void ring_init(MABY_RING* ring) {
    atomic_store(&ring->head, 0);
    atomic_store(&ring->tail, 0);
    atomic_store(&ring->failed, 0);
    atomic_store(&ring->notify, 0);
}

MABY_RING_HDL* maby_ring_create(MABY_RING_TPYE type, MABY_RING_HOST host) {
    MABY_RING_HDL* hdl = (MABY_RING_HDL*)maby_mem_calloc(sizeof(MABY_RING_HDL));
    if (hdl == NULL) goto err_1;

    switch (type) {
        case MABY_RING_SHM_CH0:
        case MABY_RING_SHM_CH1:
        case MABY_RING_SHM_CH2:
        case MABY_RING_SHM_CH3:
        case MABY_RING_SHM_CH4:
        case MABY_RING_SHM_CH5:
        case MABY_RING_SHM_CH6:
        case MABY_RING_SHM_CH7: {
            uint8_t channel = (uint8_t)(type - MABY_RING_SHM_CH0);

            MABY_SHM_ORGA* shm = shm_orga_get();
            if (shm == NULL) goto err_2;

            MABY_RING* rx = shm_orga_get_ring_rx(shm, channel);
            MABY_RING* tx = shm_orga_get_ring_tx(shm, channel);
            if (rx == NULL || tx == NULL) goto err_2;

            if (host == MABY_RING_HOST_MODEL) {
                hdl->push_ring = tx;
                hdl->pop_ring = rx;
                ring_init(tx);
                ring_init(rx);
            }
            else if (host == MABY_RING_HOST_CAN) {
                hdl->push_ring = rx;
                hdl->pop_ring = tx;
            }
            else {
                goto err_2;
            }
            break;
        }

        case MABY_RING_LOCAL:
            hdl->push_ring = (MABY_RING*)maby_mem_calloc(sizeof(MABY_RING));
            if (hdl->push_ring == NULL) goto err_2;
            hdl->pop_ring = hdl->push_ring;
            ring_init(hdl->push_ring);
            break;

        default: goto err_2;
    }

    hdl->type = type;
    hdl->host = host;

    return hdl;

err_2:
    maby_mem_free(hdl);
err_1:
    return NULL;
}

MABY_RET maby_ring_free(MABY_RING_HDL* hdl) {
    if (hdl == NULL) return MABY_ERR;

    if (hdl->type == MABY_RING_LOCAL) {
        maby_mem_free(hdl->push_ring);
    }

    maby_mem_free(hdl);

    return MABY_OK;
}

MABY_RET maby_ring_copy_pop(MABY_RING_HDL* hdl, uint8_t* data, uint32_t len) {
    if (hdl == NULL || hdl->pop_ring == NULL) return MABY_ERR;
    if (data == NULL || len == 0 || len > MABY_RING_DEPTH) return MABY_ERR;

    MABY_RING* ring = hdl->pop_ring;

    uint32_t tail = atomic_load_explicit(&ring->tail, memory_order_relaxed);
    uint32_t head = atomic_load_explicit(&ring->head, memory_order_acquire);

    if (len > head - tail) return MABY_ERR;

    uint32_t idx = tail & MABY_RING_MASK;
    uint32_t first = MABY_RING_DEPTH - idx;
    if (first > len) first = len;

    memcpy(data, &ring->data[idx], first);
    if (len > first) {
        memcpy(data + first, &ring->data[0], len - first);
    }

    atomic_store_explicit(&ring->tail, tail + len, memory_order_release);

    return MABY_OK;
}

MABY_RET maby_ring_copy_push(MABY_RING_HDL* hdl, uint8_t* data, uint32_t len) {
    if (hdl == NULL || hdl->push_ring == NULL) return MABY_ERR;
    if (data == NULL || len == 0 || len > MABY_RING_DEPTH) return MABY_ERR;

    MABY_RING* ring = hdl->push_ring;

    uint32_t head = atomic_load_explicit(&ring->head, memory_order_relaxed);
    uint32_t tail = atomic_load_explicit(&ring->tail, memory_order_acquire);

    if (len > MABY_RING_DEPTH - (head - tail)) {
        atomic_fetch_add_explicit(&ring->failed, 1, memory_order_relaxed);
        return MABY_ERR;
    }

    uint32_t idx = head & MABY_RING_MASK;
    uint32_t first = MABY_RING_DEPTH - idx;
    if (first > len) first = len;

    memcpy(&ring->data[idx], data, first);
    if (len > first) {
        memcpy(&ring->data[0], data + first, len - first);
    }

    atomic_store_explicit(&ring->head, head + len, memory_order_release);

    return MABY_OK;
}

MABY_RET maby_ring_get_used(MABY_RING_HDL* hdl, uint32_t* used) {
    if (hdl == NULL || hdl->pop_ring == NULL || used == NULL) return MABY_ERR;

    MABY_RING* ring = hdl->pop_ring;

    uint32_t tail = atomic_load_explicit(&ring->tail, memory_order_relaxed);
    uint32_t head = atomic_load_explicit(&ring->head, memory_order_acquire);

    *used = head - tail;

    return MABY_OK;
}

bool maby_ring_push_notify_request(MABY_RING_HDL* hdl) {
    if (hdl == NULL || hdl->push_ring == NULL) return false;

    return atomic_exchange_explicit(&hdl->push_ring->notify, 1u, memory_order_acq_rel) == 0u;
}

void maby_ring_push_notify_cancel(MABY_RING_HDL* hdl) {
    if (hdl == NULL || hdl->push_ring == NULL) return;

    atomic_store_explicit(&hdl->push_ring->notify, 0u, memory_order_release);
}

void maby_ring_pop_notify_clear(MABY_RING_HDL* hdl) {
    if (hdl == NULL || hdl->pop_ring == NULL) return;

    atomic_store_explicit(&hdl->pop_ring->notify, 0u, memory_order_release);
}
