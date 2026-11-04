#include "can_encode.h"
#include "maby_can_ll.h"
#include "maby_tim.h"
#include "can.h"
#include "can_config.h"
#include "shm_orga.h"

#define MABY_CAN_ENCODE(n)                                                              \
    if (hdl->isr[n] != NULL) {                                                          \
        can##n##_encode_pending(&shm->can_tx_shm.can##n, hdl->isr[n], &lost);           \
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

            default:
                break;
        }
    }

err_1:
    return NULL;
}
