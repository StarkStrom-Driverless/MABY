#include "can_encode.h"
#include "maby_can_ll.h"
#include "maby_canfd_ll.h"
#include "maby_tim.h"
#include "can.h"
#include "can_codec.h"
#include "shm_orga.h"

#include <string.h>

static int maby_can_send(const struct can_raw_frame_t* frame, void* ctx) {
    MABY_CAN_CHANNEL* ch = (MABY_CAN_CHANNEL*)ctx;

    if (ch->type == MABY_CAN_CHANNEL_CANFD) {
        return maby_canfd_ll_write_frame(ch->can_type.canfd, (MABY_CANFD_FRAME*)frame) == MABY_OK ? 0 : -1;
    }

    MABY_CAN_FRAME frm;
    if (frame->len > sizeof(frm.data)) return -1;

    frm.id = frame->id;
    frm.len = frame->len;
    memcpy(frm.data, frame->data, frame->len);
    frm.timestamp = frame->timestamp;

    return maby_can_ll_write_frame(ch->can_type.can, &frm) == MABY_OK ? 0 : -1;
}

static void maby_can_encode_all(MABY_CAN* hdl) {
    MABY_SHM_ORGA* shm = maby_shm_get(hdl->can_shm_hdl);
    uint32_t lost = 0;

    for (unsigned int i = 0; i < MABY_CAN_NUM_CHANNELS; i++) {
        MABY_CAN_CHANNEL* ch = &hdl->can[i];
        if (!ch->encode) continue;

        can_encode_pending((uint8_t)i, &shm->simulink_can_tx, maby_can_send, ch, &lost);
    }

    hdl->tx_overrun += lost;
}

static void maby_can_tx_raw(MABY_CAN_CHANNEL* ch) {
    if (ch->ring == NULL) return;

    maby_ring_pop_notify_clear(ch->ring);

    if (ch->type == MABY_CAN_CHANNEL_CANFD) {
        MABY_CANFD_FRAME frame;
        while (maby_ring_copy_pop(ch->ring, (uint8_t*)&frame, sizeof(MABY_CANFD_FRAME)) == MABY_OK) {
            maby_canfd_ll_write_frame(ch->can_type.canfd, &frame);
        }
        return;
    }

    MABY_CAN_FRAME frame;
    while (maby_ring_copy_pop(ch->ring, (uint8_t*)&frame, sizeof(MABY_CAN_FRAME)) == MABY_OK) {
        maby_can_ll_write_frame(ch->can_type.can, &frame);
    }
}

void* maby_can_encode_task(MABY_THREAD_HDL* self, void* args) {
    MABY_CAN* hdl = args;

    while (maby_thread_alive(self)) {
        MABY_IPC_MSG msg;
        MABY_RET ret = maby_ipc_wait(hdl->can_ipc_hdl, &msg);

        if (ret == MABY_TIMEOUT) continue;
        if (ret == MABY_ERR) goto err_1;

        switch (msg) {
            case MABY_IPC_MSG_CORE0_CAN:
                {
                    maby_perf_mon_update(hdl->perf_mon_hdl, MABY_PERF_MON_CxEST, maby_tim_get());
                    maby_can_encode_all(hdl);
                    for (int i = 0; i < MABY_CAN_NUM_CHANNELS; i++) {
                        maby_can_tx_raw(&hdl->can[i]);
                    }
                    maby_perf_mon_update(hdl->perf_mon_hdl, MABY_PERF_MON_CxEET, maby_tim_get());
                }
                break;

            case MABY_IPC_MSG_CAN0_TX_RAW: 
            case MABY_IPC_MSG_CAN1_TX_RAW: 
            case MABY_IPC_MSG_CAN2_TX_RAW: 
            case MABY_IPC_MSG_CAN3_TX_RAW: 
            case MABY_IPC_MSG_CAN4_TX_RAW: 
            case MABY_IPC_MSG_CAN5_TX_RAW: 
            case MABY_IPC_MSG_CAN6_TX_RAW: 
            case MABY_IPC_MSG_CAN7_TX_RAW:
                maby_can_tx_raw(&hdl->can[msg - MABY_IPC_MSG_CAN0_TX_RAW]);
                break;

            case MABY_IPC_MSG_CORE0EXIT:
                goto err_1;

            default:
                break;
        }
    }

err_1:
    return NULL;
}
