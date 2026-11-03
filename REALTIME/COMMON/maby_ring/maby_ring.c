#include "maby_ring.h"
#include "maby_mem.h"
#include "shm_orga.h"

#include <string.h>

static void ring_init(MABY_RING* ring) {
    atomic_store(&ring->head, 0);
    atomic_store(&ring->tail, 0);
    atomic_store(&ring->failed, 0);
}

MABY_RING_HDL* maby_ring_create(MABY_RING_TPYE type, MABY_RING_HOST host) {
    MABY_RING_HDL* hdl = (MABY_RING_HDL*)maby_mem_calloc(sizeof(MABY_RING_HDL));
    if (hdl == NULL) goto err_1;

    if (type == MABY_RING_SHM) {
        MABY_SHM_ORGA* shm = shm_orga_get();
        if (shm == NULL) goto err_2;

        if (host == MABY_RING_HOST_MODEL) {
            hdl->push_ring = &shm->canfd_ring_tx;
            hdl->pop_ring = &shm->canfd_ring_rx;
            ring_init(&shm->canfd_ring_tx);
            ring_init(&shm->canfd_ring_rx);
        }
        else if (host == MABY_RING_HOST_CAN) {
            hdl->push_ring = &shm->canfd_ring_rx;
            hdl->pop_ring = &shm->canfd_ring_tx;
        }
        else {
            goto err_2;
        }
    }
    else if (type == MABY_RING_LOCAL) {
        hdl->push_ring = (MABY_RING*)maby_mem_calloc(sizeof(MABY_RING));
        if (hdl->push_ring == NULL) goto err_2;
        hdl->pop_ring = hdl->push_ring;
        ring_init(hdl->push_ring);
    }
    else {
        goto err_2;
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
