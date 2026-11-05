#include "can_encode.h"
#include "maby_can_ll.h"
#include "maby_tim.h"
#include "can.h"
#include "can_config.h"
#include "shm_orga.h"

#define MABY_CAN_ENCODE(n)                                                              \
    if (hdl->can_ll[n] != NULL) {                                                          \
        can##n##_encode_pending(&shm->can_tx_shm.can##n, hdl->can_ll[n], &lost);           \
    }

static void maby_can_encode_all(MABY_CAN* hdl) {
    MABY_SHM_ORGA* shm = maby_shm_get(hdl->can_shm_hdl);

    int lost = 0;

    (void)shm;

#ifdef MABY_CAN0_ENABLED
    MABY_CAN_ENCODE(0)
#endif
#ifdef MABY_CAN1_ENABLED
    MABY_CAN_ENCODE(1)
#endif
#ifdef MABY_CAN2_ENABLED
    MABY_CAN_ENCODE(2)
#endif
#ifdef MABY_CAN3_ENABLED
    MABY_CAN_ENCODE(3)
#endif
#ifdef MABY_CAN4_ENABLED
    MABY_CAN_ENCODE(4)
#endif
#ifdef MABY_CAN5_ENABLED
    MABY_CAN_ENCODE(5)
#endif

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
                    uint64_t t0 = maby_tim_get();
                    maby_can_encode_all(hdl);
                    maby_perf_mon_update(hdl->perf_mon_hdl, MABY_PERF_MON_CxEET, maby_tim_get() - t0);
                }
                break;

            case MABY_IPC_MSG_CORE0EXIT:
                goto err_1;

            case MABY_IPC_MSG_CAN0_BAUD_500:  maby_can_ll_set_baudrate(hdl->can_ll[0], 500000); break;
            case MABY_IPC_MSG_CAN0_BAUD_1000: maby_can_ll_set_baudrate(hdl->can_ll[0], 1000000); break;
            case MABY_IPC_MSG_CAN0_START:     maby_can_ll_start(hdl->can_ll[0]); break;
            case MABY_IPC_MSG_CAN0_STOP:      maby_can_ll_stop(hdl->can_ll[0]); break;

            case MABY_IPC_MSG_CAN1_BAUD_500:  maby_can_ll_set_baudrate(hdl->can_ll[1], 500000); break;
            case MABY_IPC_MSG_CAN1_BAUD_1000: maby_can_ll_set_baudrate(hdl->can_ll[1], 1000000); break;
            case MABY_IPC_MSG_CAN1_START:     maby_can_ll_start(hdl->can_ll[1]); break;
            case MABY_IPC_MSG_CAN1_STOP:      maby_can_ll_stop(hdl->can_ll[1]); break;

            case MABY_IPC_MSG_CAN2_BAUD_500:  maby_can_ll_set_baudrate(hdl->can_ll[2], 500000); break;
            case MABY_IPC_MSG_CAN2_BAUD_1000: maby_can_ll_set_baudrate(hdl->can_ll[2], 1000000); break;
            case MABY_IPC_MSG_CAN2_START:     maby_can_ll_start(hdl->can_ll[2]); break;
            case MABY_IPC_MSG_CAN2_STOP:      maby_can_ll_stop(hdl->can_ll[2]); break;

            case MABY_IPC_MSG_CAN3_BAUD_500:  maby_can_ll_set_baudrate(hdl->can_ll[3], 500000); break;
            case MABY_IPC_MSG_CAN3_BAUD_1000: maby_can_ll_set_baudrate(hdl->can_ll[3], 1000000); break;
            case MABY_IPC_MSG_CAN3_START:     maby_can_ll_start(hdl->can_ll[3]); break;
            case MABY_IPC_MSG_CAN3_STOP:      maby_can_ll_stop(hdl->can_ll[3]); break;

            case MABY_IPC_MSG_CAN4_BAUD_500:  maby_can_ll_set_baudrate(hdl->can_ll[4], 500000); break;
            case MABY_IPC_MSG_CAN4_BAUD_1000: maby_can_ll_set_baudrate(hdl->can_ll[4], 1000000); break;
            case MABY_IPC_MSG_CAN4_START:     maby_can_ll_start(hdl->can_ll[4]); break;
            case MABY_IPC_MSG_CAN4_STOP:      maby_can_ll_stop(hdl->can_ll[4]); break;

            case MABY_IPC_MSG_CAN5_BAUD_500:  maby_can_ll_set_baudrate(hdl->can_ll[5], 500000); break;
            case MABY_IPC_MSG_CAN5_BAUD_1000: maby_can_ll_set_baudrate(hdl->can_ll[5], 1000000); break;
            case MABY_IPC_MSG_CAN5_START:     maby_can_ll_start(hdl->can_ll[5]); break;
            case MABY_IPC_MSG_CAN5_STOP:      maby_can_ll_stop(hdl->can_ll[5]); break;

            default:
                break;
        }
    }

err_1:
    return NULL;
}
