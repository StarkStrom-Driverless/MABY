#include "maby_canfd_ll.h"
#include "maby_mem.h"

MABY_CANFD_LL_HDL* maby_canfd_ll_init(uint8_t channel, uint32_t baudrate) {
    MABY_CANFD_LL_HDL* hdl = maby_mem_calloc(sizeof(MABY_CANFD_LL_HDL));
    if (hdl == NULL) return NULL;

    hdl->fd = -1;
    hdl->channel = channel;

    return hdl;
}

MABY_RET maby_canfd_ll_deinit(MABY_CANFD_LL_HDL* hdl) {
    if (hdl == NULL) return MABY_ERR;

    maby_mem_free(hdl);

    return MABY_OK;
}

MABY_RET maby_canfd_ll_set_baudrate(MABY_CANFD_LL_HDL* hdl, uint32_t baudrate) {
    if (hdl == NULL) return MABY_ERR;

    return MABY_OK;
}

MABY_RET maby_canfd_ll_start(MABY_CANFD_LL_HDL* hdl) {
    if (hdl == NULL) return MABY_ERR;

    return MABY_OK;
}

MABY_RET maby_canfd_ll_stop(MABY_CANFD_LL_HDL* hdl) {
    if (hdl == NULL) return MABY_ERR;

    return MABY_OK;
}

MABY_RET maby_canfd_ll_read_frame(MABY_CANFD_LL_HDL* hdl, MABY_CANFD_FRAME* frame) {
    return MABY_ERR;
}

MABY_RET maby_canfd_ll_write_frame(MABY_CANFD_LL_HDL* hdl, const MABY_CANFD_FRAME* frame) {
    if (hdl == NULL || frame == NULL) return MABY_ERR;

    return MABY_OK;
}

int32_t maby_canfd_ll_get_received_frames(MABY_CANFD_LL_HDL* hdl) {
    return 0;
}
