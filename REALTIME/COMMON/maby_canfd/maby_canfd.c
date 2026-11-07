#include "maby_canfd.h"
#include "maby_mem.h"
#include "model.h"

#include <stddef.h>


MABY_CANFD_HDL* maby_canfd_create(uint8_t channel, MABY* model, uint32_t baudrate) {
    MABY_CANFD_HDL* hdl = NULL;
    MABY_RING_TPYE ring_type = MABY_RING_LOCAL;
    MABY_IPC_MSG baud_500 = MABY_IPC_MSG_NONE;
    MABY_IPC_MSG baud_1000 = MABY_IPC_MSG_NONE;
    MABY_IPC_MSG baud_5000 = MABY_IPC_MSG_NONE;
    MABY_IPC_MSG start = MABY_IPC_MSG_NONE;
    uint32_t cfg_baud = 0;

    if (model == NULL || model->can_ipc_hdl == NULL) goto err_1;

    hdl = maby_mem_calloc(sizeof(MABY_CANFD_HDL));
    if (hdl == NULL) goto err_1;

    switch (channel) {
        case 0:
#if MABY_CONFIG_ENABLED(TGTSYS_CONFIG_CAN0) && MABY_CONFIG_CANFD(TGTSYS_CONFIG_CAN0)
#if MABY_CONFIG_PASS(TGTSYS_CONFIG_CAN0)
            ring_type = MABY_RING_SHM_CH0;
#endif
            baud_500  = MABY_IPC_MSG_CAN0_BAUD_500;
            baud_1000 = MABY_IPC_MSG_CAN0_BAUD_1000;
            baud_5000 = MABY_IPC_MSG_CAN0_BAUD_5000;
            start     = MABY_IPC_MSG_CAN0_START;
            cfg_baud  = MABY_CONFIG_BAUD(TGTSYS_CONFIG_CAN0);
            hdl->tx_raw = MABY_IPC_MSG_CAN0_TX_RAW;
            break;
#else
            goto err_2;
#endif
        case 1:
#if MABY_CONFIG_ENABLED(TGTSYS_CONFIG_CAN1) && MABY_CONFIG_CANFD(TGTSYS_CONFIG_CAN1)
#if MABY_CONFIG_PASS(TGTSYS_CONFIG_CAN1)
            ring_type = MABY_RING_SHM_CH1;
#endif
            baud_500  = MABY_IPC_MSG_CAN1_BAUD_500;
            baud_1000 = MABY_IPC_MSG_CAN1_BAUD_1000;
            baud_5000 = MABY_IPC_MSG_CAN1_BAUD_5000;
            start     = MABY_IPC_MSG_CAN1_START;
            cfg_baud  = MABY_CONFIG_BAUD(TGTSYS_CONFIG_CAN1);
            hdl->tx_raw = MABY_IPC_MSG_CAN1_TX_RAW;
            break;
#else
            goto err_2;
#endif
        case 2:
#if MABY_CONFIG_ENABLED(TGTSYS_CONFIG_CAN2) && MABY_CONFIG_CANFD(TGTSYS_CONFIG_CAN2)
#if MABY_CONFIG_PASS(TGTSYS_CONFIG_CAN2)
            ring_type = MABY_RING_SHM_CH2;
#endif
            baud_500  = MABY_IPC_MSG_CAN2_BAUD_500;
            baud_1000 = MABY_IPC_MSG_CAN2_BAUD_1000;
            baud_5000 = MABY_IPC_MSG_CAN2_BAUD_5000;
            start     = MABY_IPC_MSG_CAN2_START;
            cfg_baud  = MABY_CONFIG_BAUD(TGTSYS_CONFIG_CAN2);
            hdl->tx_raw = MABY_IPC_MSG_CAN2_TX_RAW;
            break;
#else
            goto err_2;
#endif
        case 3:
#if MABY_CONFIG_ENABLED(TGTSYS_CONFIG_CAN3) && MABY_CONFIG_CANFD(TGTSYS_CONFIG_CAN3)
#if MABY_CONFIG_PASS(TGTSYS_CONFIG_CAN3)
            ring_type = MABY_RING_SHM_CH3;
#endif
            baud_500  = MABY_IPC_MSG_CAN3_BAUD_500;
            baud_1000 = MABY_IPC_MSG_CAN3_BAUD_1000;
            baud_5000 = MABY_IPC_MSG_CAN3_BAUD_5000;
            start     = MABY_IPC_MSG_CAN3_START;
            cfg_baud  = MABY_CONFIG_BAUD(TGTSYS_CONFIG_CAN3);
            hdl->tx_raw = MABY_IPC_MSG_CAN3_TX_RAW;
            break;
#else
            goto err_2;
#endif
        case 4:
#if MABY_CONFIG_ENABLED(TGTSYS_CONFIG_CAN4) && MABY_CONFIG_CANFD(TGTSYS_CONFIG_CAN4)
#if MABY_CONFIG_PASS(TGTSYS_CONFIG_CAN4)
            ring_type = MABY_RING_SHM_CH4;
#endif
            baud_500  = MABY_IPC_MSG_CAN4_BAUD_500;
            baud_1000 = MABY_IPC_MSG_CAN4_BAUD_1000;
            baud_5000 = MABY_IPC_MSG_CAN4_BAUD_5000;
            start     = MABY_IPC_MSG_CAN4_START;
            cfg_baud  = MABY_CONFIG_BAUD(TGTSYS_CONFIG_CAN4);
            hdl->tx_raw = MABY_IPC_MSG_CAN4_TX_RAW;
            break;
#else
            goto err_2;
#endif
        case 5:
#if MABY_CONFIG_ENABLED(TGTSYS_CONFIG_CAN5) && MABY_CONFIG_CANFD(TGTSYS_CONFIG_CAN5)
#if MABY_CONFIG_PASS(TGTSYS_CONFIG_CAN5)
            ring_type = MABY_RING_SHM_CH5;
#endif
            baud_500  = MABY_IPC_MSG_CAN5_BAUD_500;
            baud_1000 = MABY_IPC_MSG_CAN5_BAUD_1000;
            baud_5000 = MABY_IPC_MSG_CAN5_BAUD_5000;
            start     = MABY_IPC_MSG_CAN5_START;
            cfg_baud  = MABY_CONFIG_BAUD(TGTSYS_CONFIG_CAN5);
            hdl->tx_raw = MABY_IPC_MSG_CAN5_TX_RAW;
            break;
#else
            goto err_2;
#endif
        case 6:
#if MABY_CONFIG_ENABLED(TGTSYS_CONFIG_CAN6) && MABY_CONFIG_CANFD(TGTSYS_CONFIG_CAN6)
#if MABY_CONFIG_PASS(TGTSYS_CONFIG_CAN6)
            ring_type = MABY_RING_SHM_CH6;
#endif
            baud_500  = MABY_IPC_MSG_CAN6_BAUD_500;
            baud_1000 = MABY_IPC_MSG_CAN6_BAUD_1000;
            baud_5000 = MABY_IPC_MSG_CAN6_BAUD_5000;
            start     = MABY_IPC_MSG_CAN6_START;
            cfg_baud  = MABY_CONFIG_BAUD(TGTSYS_CONFIG_CAN6);
            hdl->tx_raw = MABY_IPC_MSG_CAN6_TX_RAW;
            break;
#else
            goto err_2;
#endif
        case 7:
#if MABY_CONFIG_ENABLED(TGTSYS_CONFIG_CAN7) && MABY_CONFIG_CANFD(TGTSYS_CONFIG_CAN7)
#if MABY_CONFIG_PASS(TGTSYS_CONFIG_CAN7)
            ring_type = MABY_RING_SHM_CH7;
#endif
            baud_500  = MABY_IPC_MSG_CAN7_BAUD_500;
            baud_1000 = MABY_IPC_MSG_CAN7_BAUD_1000;
            baud_5000 = MABY_IPC_MSG_CAN7_BAUD_5000;
            start     = MABY_IPC_MSG_CAN7_START;
            cfg_baud  = MABY_CONFIG_BAUD(TGTSYS_CONFIG_CAN7);
            hdl->tx_raw = MABY_IPC_MSG_CAN7_TX_RAW;
            break;
#else
            goto err_2;
#endif
        default:
            goto err_2;
    }

    if (baudrate == 0u) baudrate = cfg_baud;

    MABY_IPC_MSG baud = MABY_IPC_MSG_NONE;
    if (baudrate != cfg_baud) {
        switch (baudrate) {
            case 500000:  baud = baud_500;  break;
            case 1000000: baud = baud_1000; break;
            case 5000000: baud = baud_5000; break;
            default:      goto err_2;
        }
    }

    if (ring_type != MABY_RING_LOCAL) {
        hdl->ring = maby_ring_create(ring_type, MABY_RING_HOST_MODEL);
        if (hdl->ring == NULL) goto err_2;
    }

    hdl->ipc = model->can_ipc_hdl;
    hdl->channel = channel;

    if (baud != MABY_IPC_MSG_NONE) {
        if (maby_ipc_notify(hdl->ipc, baud) != MABY_OK) goto err_3;
    }
    if (maby_ipc_notify(hdl->ipc, start) != MABY_OK) goto err_3;

    return hdl;

err_3:
    if (hdl->ring != NULL) maby_ring_free(hdl->ring);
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
