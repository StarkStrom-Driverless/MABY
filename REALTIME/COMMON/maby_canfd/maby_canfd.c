#include "maby_canfd.h"
#include "maby_mem.h"
#include "model.h"

#include <stddef.h>


MABY_CANFD_HDL* maby_canfd_create(uint8_t channel, MABY* model, bool pass) {
    MABY_CANFD_HDL* hdl = NULL;

    if (model == NULL || model->can_ipc_hdl == NULL) goto err_1;
    if (channel >= MABY_MODEL_CAN_CHANNELS) goto err_1;

    hdl = maby_mem_calloc(sizeof(MABY_CANFD_HDL));
    if (hdl == NULL) goto err_1;

    if (pass) {
        hdl->ring = maby_ring_create((MABY_RING_TPYE)(MABY_RING_SHM_CH0 + channel), MABY_RING_HOST_MODEL);
        if (hdl->ring == NULL) goto err_2;
    }

    hdl->ipc = model->can_ipc_hdl;
    hdl->channel = channel;
    hdl->tx_raw = MABY_IPC_MSG_CAN_TX_RAW(channel);

    return hdl;

err_2:
    maby_mem_free(hdl);
err_1:
    return NULL;
}

MABY_RET maby_canfd_free(MABY_CANFD_HDL* hdl) {
    if (hdl == NULL) return MABY_ERR;

    if (hdl->ring != NULL) maby_ring_free(hdl->ring);
    maby_mem_free(hdl);

    return MABY_OK;
}

MABY_RET maby_canfd_write(MABY_CANFD_HDL* hdl, MABY_CANFD_FRAME* frame) {
    if (hdl == NULL || frame == NULL) return MABY_ERR;
    if (frame->len > MABY_CANFD_MAX_DLEN) return MABY_ERR;

    if (maby_ring_copy_push(hdl->ring, (uint8_t*)frame, sizeof(MABY_CANFD_FRAME)) != MABY_OK) return MABY_ERR;

    if (maby_ring_push_notify_request(hdl->ring)) {
        if (maby_ipc_notify(hdl->ipc, hdl->tx_raw) != MABY_OK) maby_ring_push_notify_cancel(hdl->ring);
    }

    return MABY_OK;
}

MABY_RET maby_canfd_received_frames(MABY_CANFD_HDL* hdl, uint8_t* frames) {
    if (hdl == NULL || frames == NULL) return MABY_ERR;

    uint32_t used;
    if (maby_ring_get_used(hdl->ring, &used) != MABY_OK) return MABY_ERR;

    uint32_t n = used / sizeof(MABY_CANFD_FRAME);
    *frames = (n > UINT8_MAX) ? UINT8_MAX : (uint8_t)n;

    return MABY_OK;
}

MABY_RET maby_canfd_read(MABY_CANFD_HDL* hdl, MABY_CANFD_FRAME* frame) {
    if (hdl == NULL || frame == NULL) return MABY_ERR;

    return maby_ring_copy_pop(hdl->ring, (uint8_t*)frame, sizeof(MABY_CANFD_FRAME));
}
