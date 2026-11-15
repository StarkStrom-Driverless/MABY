#include "maby_can_ll.h"
#include "maby_mem.h"

MABY_CAN_LL_HDL* maby_can_ll_init(uint8_t channel, uint32_t baudrate) {
    MABY_CAN_LL_HDL* hdl = maby_mem_calloc(sizeof(MABY_CAN_LL_HDL));
    if (hdl == NULL) return NULL;

    hdl->fd = -1;
    hdl->channel = channel;

    return hdl;
}

MABY_RET maby_can_ll_deinit(MABY_CAN_LL_HDL* hdl) {
    if (hdl == NULL) return MABY_ERR;

    maby_mem_free(hdl);

    return MABY_OK;
}

MABY_RET maby_can_ll_set_baudrate(MABY_CAN_LL_HDL* hdl, uint32_t baudrate) {
    if (hdl == NULL) return MABY_ERR;

    return MABY_OK;
}

MABY_RET maby_can_ll_start(MABY_CAN_LL_HDL* hdl) {
    if (hdl == NULL) return MABY_ERR;

    return MABY_OK;
}

MABY_RET maby_can_ll_stop(MABY_CAN_LL_HDL* hdl) {
    if (hdl == NULL) return MABY_ERR;

    return MABY_OK;
}

MABY_RET maby_can_ll_read_frame(MABY_CAN_LL_HDL* hdl, MABY_CAN_FRAME* frame) {
    return MABY_ERR;
}

MABY_RET maby_can_ll_write_frame(MABY_CAN_LL_HDL* hdl, const MABY_CAN_FRAME* frame) {
    if (hdl == NULL || frame == NULL) return MABY_ERR;

    return MABY_OK;
}

int32_t maby_can_ll_get_received_frames(MABY_CAN_LL_HDL* hdl) {
    return 0;
}
