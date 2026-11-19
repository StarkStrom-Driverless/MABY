#include "maby_canfd_ll.h"
#include "maby_can_stb.h"
#include "maby_mem.h"

typedef struct {
    MABY_CANFD_LL_HDL pub;
    MABY_CAN_STB_HDL* stb;
} MABY_CANFD_LL_PRIV;


MABY_CANFD_LL_HDL* maby_canfd_ll_init(uint8_t channel, uint32_t baudrate) {
    MABY_CANFD_LL_PRIV* priv = maby_mem_calloc(sizeof(MABY_CANFD_LL_PRIV));
    if (priv == NULL) goto err_1;

    priv->pub.fd = -1;
    priv->pub.channel = channel;

    priv->stb = maby_can_stb_create((MABY_CAN_STB_T)(MABY_CAN_STB_CAN0 + channel));
    if (priv->stb == NULL) goto err_2;
    if (maby_can_stb_deactivate(priv->stb) != MABY_OK) goto err_3;

    return &priv->pub;

err_3:
    maby_can_stb_free(priv->stb);
err_2:
    maby_mem_free(priv);
err_1:
    return NULL;
}

MABY_RET maby_canfd_ll_deinit(MABY_CANFD_LL_HDL* hdl) {
    if (hdl == NULL) return MABY_ERR;

    MABY_CANFD_LL_PRIV* priv = (MABY_CANFD_LL_PRIV*)hdl;

    maby_can_stb_free(priv->stb);
    maby_mem_free(priv);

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
