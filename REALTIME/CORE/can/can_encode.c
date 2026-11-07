#include "can_encode.h"
#include "maby_can_ll.h"
#include "maby_canfd_ll.h"
#include "maby_tim.h"
#include "can.h"
#include "can_config.h"
#include "shm_orga.h"

static void maby_can_encode_all(MABY_CAN* hdl) {
    MABY_SHM_ORGA* shm = maby_shm_get(hdl->can_shm_hdl);

    int lost = 0;

    (void)shm;

#if MABY_CONFIG_ENCODE(TGTSYS_CONFIG_CAN0)
    can0_encode_pending(&shm->can_tx_shm.can0, hdl->can[0].can_type.can, &lost);
#endif
#if MABY_CONFIG_ENCODE(TGTSYS_CONFIG_CAN1)
    can1_encode_pending(&shm->can_tx_shm.can1, hdl->can[1].can_type.can, &lost);
#endif
#if MABY_CONFIG_ENCODE(TGTSYS_CONFIG_CAN2)
    can2_encode_pending(&shm->can_tx_shm.can2, hdl->can[2].can_type.can, &lost);
#endif
#if MABY_CONFIG_ENCODE(TGTSYS_CONFIG_CAN3)
    can3_encode_pending(&shm->can_tx_shm.can3, hdl->can[3].can_type.can, &lost);
#endif
#if MABY_CONFIG_ENCODE(TGTSYS_CONFIG_CAN4)
    can4_encode_pending(&shm->can_tx_shm.can4, hdl->can[4].can_type.can, &lost);
#endif
#if MABY_CONFIG_ENCODE(TGTSYS_CONFIG_CAN5)
    can5_encode_pending(&shm->can_tx_shm.can5, hdl->can[5].can_type.can, &lost);
#endif
#if MABY_CONFIG_ENCODE(TGTSYS_CONFIG_CAN6)
    can6_encode_pending(&shm->can_tx_shm.can6, hdl->can[6].can_type.can, &lost);
#endif
#if MABY_CONFIG_ENCODE(TGTSYS_CONFIG_CAN7)
    can7_encode_pending(&shm->can_tx_shm.can7, hdl->can[7].can_type.can, &lost);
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
                    maby_perf_mon_update(hdl->perf_mon_hdl, MABY_PERF_MON_CxEST, maby_tim_get());
                    maby_can_encode_all(hdl);
                    maby_perf_mon_update(hdl->perf_mon_hdl, MABY_PERF_MON_CxEET, maby_tim_get());
                }
                break;

            case MABY_IPC_MSG_CORE0EXIT:
                goto err_1;

#if MABY_CONFIG_CAN(TGTSYS_CONFIG_CAN0)
            case MABY_IPC_MSG_CAN0_BAUD_500:  maby_can_ll_set_baudrate(hdl->can[0].can_type.can, 500000); break;
            case MABY_IPC_MSG_CAN0_BAUD_1000: maby_can_ll_set_baudrate(hdl->can[0].can_type.can, 1000000); break;
            case MABY_IPC_MSG_CAN0_START:     maby_can_ll_start(hdl->can[0].can_type.can); break;
            case MABY_IPC_MSG_CAN0_STOP:      maby_can_ll_stop(hdl->can[0].can_type.can); break;
#else
            case MABY_IPC_MSG_CAN0_BAUD_500:  maby_canfd_ll_set_baudrate(hdl->can[0].can_type.canfd, 500000); break;
            case MABY_IPC_MSG_CAN0_BAUD_1000: maby_canfd_ll_set_baudrate(hdl->can[0].can_type.canfd, 1000000); break;
            case MABY_IPC_MSG_CAN0_BAUD_5000: maby_canfd_ll_set_baudrate(hdl->can[0].can_type.canfd, 5000000); break;
            case MABY_IPC_MSG_CAN0_START:     maby_canfd_ll_start(hdl->can[0].can_type.canfd); break;
            case MABY_IPC_MSG_CAN0_STOP:      maby_canfd_ll_stop(hdl->can[0].can_type.canfd); break;
#endif

#if MABY_CONFIG_CAN(TGTSYS_CONFIG_CAN1)
            case MABY_IPC_MSG_CAN1_BAUD_500:  maby_can_ll_set_baudrate(hdl->can[1].can_type.can, 500000); break;
            case MABY_IPC_MSG_CAN1_BAUD_1000: maby_can_ll_set_baudrate(hdl->can[1].can_type.can, 1000000); break;
            case MABY_IPC_MSG_CAN1_START:     maby_can_ll_start(hdl->can[1].can_type.can); break;
            case MABY_IPC_MSG_CAN1_STOP:      maby_can_ll_stop(hdl->can[1].can_type.can); break;
#else
            case MABY_IPC_MSG_CAN1_BAUD_500:  maby_canfd_ll_set_baudrate(hdl->can[1].can_type.canfd, 500000); break;
            case MABY_IPC_MSG_CAN1_BAUD_1000: maby_canfd_ll_set_baudrate(hdl->can[1].can_type.canfd, 1000000); break;
            case MABY_IPC_MSG_CAN1_BAUD_5000: maby_canfd_ll_set_baudrate(hdl->can[1].can_type.canfd, 5000000); break;
            case MABY_IPC_MSG_CAN1_START:     maby_canfd_ll_start(hdl->can[1].can_type.canfd); break;
            case MABY_IPC_MSG_CAN1_STOP:      maby_canfd_ll_stop(hdl->can[1].can_type.canfd); break;
#endif

#if MABY_CONFIG_CAN(TGTSYS_CONFIG_CAN2)
            case MABY_IPC_MSG_CAN2_BAUD_500:  maby_can_ll_set_baudrate(hdl->can[2].can_type.can, 500000); break;
            case MABY_IPC_MSG_CAN2_BAUD_1000: maby_can_ll_set_baudrate(hdl->can[2].can_type.can, 1000000); break;
            case MABY_IPC_MSG_CAN2_START:     maby_can_ll_start(hdl->can[2].can_type.can); break;
            case MABY_IPC_MSG_CAN2_STOP:      maby_can_ll_stop(hdl->can[2].can_type.can); break;
#else
            case MABY_IPC_MSG_CAN2_BAUD_500:  maby_canfd_ll_set_baudrate(hdl->can[2].can_type.canfd, 500000); break;
            case MABY_IPC_MSG_CAN2_BAUD_1000: maby_canfd_ll_set_baudrate(hdl->can[2].can_type.canfd, 1000000); break;
            case MABY_IPC_MSG_CAN2_BAUD_5000: maby_canfd_ll_set_baudrate(hdl->can[2].can_type.canfd, 5000000); break;
            case MABY_IPC_MSG_CAN2_START:     maby_canfd_ll_start(hdl->can[2].can_type.canfd); break;
            case MABY_IPC_MSG_CAN2_STOP:      maby_canfd_ll_stop(hdl->can[2].can_type.canfd); break;
#endif

#if MABY_CONFIG_CAN(TGTSYS_CONFIG_CAN3)
            case MABY_IPC_MSG_CAN3_BAUD_500:  maby_can_ll_set_baudrate(hdl->can[3].can_type.can, 500000); break;
            case MABY_IPC_MSG_CAN3_BAUD_1000: maby_can_ll_set_baudrate(hdl->can[3].can_type.can, 1000000); break;
            case MABY_IPC_MSG_CAN3_START:     maby_can_ll_start(hdl->can[3].can_type.can); break;
            case MABY_IPC_MSG_CAN3_STOP:      maby_can_ll_stop(hdl->can[3].can_type.can); break;
#else
            case MABY_IPC_MSG_CAN3_BAUD_500:  maby_canfd_ll_set_baudrate(hdl->can[3].can_type.canfd, 500000); break;
            case MABY_IPC_MSG_CAN3_BAUD_1000: maby_canfd_ll_set_baudrate(hdl->can[3].can_type.canfd, 1000000); break;
            case MABY_IPC_MSG_CAN3_BAUD_5000: maby_canfd_ll_set_baudrate(hdl->can[3].can_type.canfd, 5000000); break;
            case MABY_IPC_MSG_CAN3_START:     maby_canfd_ll_start(hdl->can[3].can_type.canfd); break;
            case MABY_IPC_MSG_CAN3_STOP:      maby_canfd_ll_stop(hdl->can[3].can_type.canfd); break;
#endif

#if MABY_CONFIG_CAN(TGTSYS_CONFIG_CAN4)
            case MABY_IPC_MSG_CAN4_BAUD_500:  maby_can_ll_set_baudrate(hdl->can[4].can_type.can, 500000); break;
            case MABY_IPC_MSG_CAN4_BAUD_1000: maby_can_ll_set_baudrate(hdl->can[4].can_type.can, 1000000); break;
            case MABY_IPC_MSG_CAN4_START:     maby_can_ll_start(hdl->can[4].can_type.can); break;
            case MABY_IPC_MSG_CAN4_STOP:      maby_can_ll_stop(hdl->can[4].can_type.can); break;
#else
            case MABY_IPC_MSG_CAN4_BAUD_500:  maby_canfd_ll_set_baudrate(hdl->can[4].can_type.canfd, 500000); break;
            case MABY_IPC_MSG_CAN4_BAUD_1000: maby_canfd_ll_set_baudrate(hdl->can[4].can_type.canfd, 1000000); break;
            case MABY_IPC_MSG_CAN4_BAUD_5000: maby_canfd_ll_set_baudrate(hdl->can[4].can_type.canfd, 5000000); break;
            case MABY_IPC_MSG_CAN4_START:     maby_canfd_ll_start(hdl->can[4].can_type.canfd); break;
            case MABY_IPC_MSG_CAN4_STOP:      maby_canfd_ll_stop(hdl->can[4].can_type.canfd); break;
#endif

#if MABY_CONFIG_CAN(TGTSYS_CONFIG_CAN5)
            case MABY_IPC_MSG_CAN5_BAUD_500:  maby_can_ll_set_baudrate(hdl->can[5].can_type.can, 500000); break;
            case MABY_IPC_MSG_CAN5_BAUD_1000: maby_can_ll_set_baudrate(hdl->can[5].can_type.can, 1000000); break;
            case MABY_IPC_MSG_CAN5_START:     maby_can_ll_start(hdl->can[5].can_type.can); break;
            case MABY_IPC_MSG_CAN5_STOP:      maby_can_ll_stop(hdl->can[5].can_type.can); break;
#else
            case MABY_IPC_MSG_CAN5_BAUD_500:  maby_canfd_ll_set_baudrate(hdl->can[5].can_type.canfd, 500000); break;
            case MABY_IPC_MSG_CAN5_BAUD_1000: maby_canfd_ll_set_baudrate(hdl->can[5].can_type.canfd, 1000000); break;
            case MABY_IPC_MSG_CAN5_BAUD_5000: maby_canfd_ll_set_baudrate(hdl->can[5].can_type.canfd, 5000000); break;
            case MABY_IPC_MSG_CAN5_START:     maby_canfd_ll_start(hdl->can[5].can_type.canfd); break;
            case MABY_IPC_MSG_CAN5_STOP:      maby_canfd_ll_stop(hdl->can[5].can_type.canfd); break;
#endif

#if MABY_CONFIG_CAN(TGTSYS_CONFIG_CAN6)
            case MABY_IPC_MSG_CAN6_BAUD_500:  maby_can_ll_set_baudrate(hdl->can[6].can_type.can, 500000); break;
            case MABY_IPC_MSG_CAN6_BAUD_1000: maby_can_ll_set_baudrate(hdl->can[6].can_type.can, 1000000); break;
            case MABY_IPC_MSG_CAN6_START:     maby_can_ll_start(hdl->can[6].can_type.can); break;
            case MABY_IPC_MSG_CAN6_STOP:      maby_can_ll_stop(hdl->can[6].can_type.can); break;
#else
            case MABY_IPC_MSG_CAN6_BAUD_500:  maby_canfd_ll_set_baudrate(hdl->can[6].can_type.canfd, 500000); break;
            case MABY_IPC_MSG_CAN6_BAUD_1000: maby_canfd_ll_set_baudrate(hdl->can[6].can_type.canfd, 1000000); break;
            case MABY_IPC_MSG_CAN6_BAUD_5000: maby_canfd_ll_set_baudrate(hdl->can[6].can_type.canfd, 5000000); break;
            case MABY_IPC_MSG_CAN6_START:     maby_canfd_ll_start(hdl->can[6].can_type.canfd); break;
            case MABY_IPC_MSG_CAN6_STOP:      maby_canfd_ll_stop(hdl->can[6].can_type.canfd); break;
#endif

#if MABY_CONFIG_CAN(TGTSYS_CONFIG_CAN7)
            case MABY_IPC_MSG_CAN7_BAUD_500:  maby_can_ll_set_baudrate(hdl->can[7].can_type.can, 500000); break;
            case MABY_IPC_MSG_CAN7_BAUD_1000: maby_can_ll_set_baudrate(hdl->can[7].can_type.can, 1000000); break;
            case MABY_IPC_MSG_CAN7_START:     maby_can_ll_start(hdl->can[7].can_type.can); break;
            case MABY_IPC_MSG_CAN7_STOP:      maby_can_ll_stop(hdl->can[7].can_type.can); break;
#else
            case MABY_IPC_MSG_CAN7_BAUD_500:  maby_canfd_ll_set_baudrate(hdl->can[7].can_type.canfd, 500000); break;
            case MABY_IPC_MSG_CAN7_BAUD_1000: maby_canfd_ll_set_baudrate(hdl->can[7].can_type.canfd, 1000000); break;
            case MABY_IPC_MSG_CAN7_BAUD_5000: maby_canfd_ll_set_baudrate(hdl->can[7].can_type.canfd, 5000000); break;
            case MABY_IPC_MSG_CAN7_START:     maby_canfd_ll_start(hdl->can[7].can_type.canfd); break;
            case MABY_IPC_MSG_CAN7_STOP:      maby_canfd_ll_stop(hdl->can[7].can_type.canfd); break;
#endif

            default:
                break;
        }
    }

err_1:
    return NULL;
}
