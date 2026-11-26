#include "model.h"
#include "maby_ipc.h"
#include "maby_mem.h"
#include "maby_thread.h"
#include "maby_isr.h"
#include "maby_tim.h"
#include "maby_can.h"

#include "can_codec.h"
#include "shm_orga.h"

#include MABY_RTW_HEADER

#include <errno.h>
#include <time.h>
#include <stdio.h>

#define MABY_MODEL_POLL_MS 50u

MABY* maby_engine_model_create_hdl(void) {
    MABY* hdl = maby_mem_calloc(sizeof(MABY));
    if (hdl == NULL) {
        return NULL;
    }

    return hdl;
}

void maby_engine_model_destroy_hdl(MABY* hdl) {
    if (hdl == NULL) {
        return;
    }

    if (hdl->thread_hdl != NULL) {
        maby_engine_model_stop(hdl);
    }

    maby_mem_free(hdl);
}

/*---------------------------------------------------------------------------*/


static MABY_RET maby_engine_model_can_open(MABY* hdl) {
#if MABY_CONFIG_ENABLED(TGTSYS_CONFIG_CAN0) && MABY_CONFIG_CAN(TGTSYS_CONFIG_CAN0)
    hdl->can[0] = maby_can_create(0, hdl, MABY_CONFIG_BAUD(TGTSYS_CONFIG_CAN0));
    if (hdl->can[0] == NULL) return MABY_ERR;
#endif
#if MABY_CONFIG_ENABLED(TGTSYS_CONFIG_CAN1) && MABY_CONFIG_CAN(TGTSYS_CONFIG_CAN1)
    hdl->can[1] = maby_can_create(1, hdl, MABY_CONFIG_BAUD(TGTSYS_CONFIG_CAN1));
    if (hdl->can[1] == NULL) return MABY_ERR;
#endif
#if MABY_CONFIG_ENABLED(TGTSYS_CONFIG_CAN2) && MABY_CONFIG_CAN(TGTSYS_CONFIG_CAN2)
    hdl->can[2] = maby_can_create(2, hdl, MABY_CONFIG_BAUD(TGTSYS_CONFIG_CAN2));
    if (hdl->can[2] == NULL) return MABY_ERR;
#endif
#if MABY_CONFIG_ENABLED(TGTSYS_CONFIG_CAN3) && MABY_CONFIG_CAN(TGTSYS_CONFIG_CAN3)
    hdl->can[3] = maby_can_create(3, hdl, MABY_CONFIG_BAUD(TGTSYS_CONFIG_CAN3));
    if (hdl->can[3] == NULL) return MABY_ERR;
#endif
#if MABY_CONFIG_ENABLED(TGTSYS_CONFIG_CAN4) && MABY_CONFIG_CAN(TGTSYS_CONFIG_CAN4)
    hdl->can[4] = maby_can_create(4, hdl, MABY_CONFIG_BAUD(TGTSYS_CONFIG_CAN4));
    if (hdl->can[4] == NULL) return MABY_ERR;
#endif
#if MABY_CONFIG_ENABLED(TGTSYS_CONFIG_CAN5) && MABY_CONFIG_CAN(TGTSYS_CONFIG_CAN5)
    hdl->can[5] = maby_can_create(5, hdl, MABY_CONFIG_BAUD(TGTSYS_CONFIG_CAN5));
    if (hdl->can[5] == NULL) return MABY_ERR;
#endif
#if MABY_CONFIG_ENABLED(TGTSYS_CONFIG_CAN6) && MABY_CONFIG_CAN(TGTSYS_CONFIG_CAN6)
    hdl->can[6] = maby_can_create(6, hdl, MABY_CONFIG_BAUD(TGTSYS_CONFIG_CAN6));
    if (hdl->can[6] == NULL) return MABY_ERR;
#endif
#if MABY_CONFIG_ENABLED(TGTSYS_CONFIG_CAN7) && MABY_CONFIG_CAN(TGTSYS_CONFIG_CAN7)
    hdl->can[7] = maby_can_create(7, hdl, MABY_CONFIG_BAUD(TGTSYS_CONFIG_CAN7));
    if (hdl->can[7] == NULL) return MABY_ERR;
#endif

#if MABY_CONFIG_ENABLED(TGTSYS_CONFIG_CAN0) && MABY_CONFIG_CANFD(TGTSYS_CONFIG_CAN0) && (MABY_MODEL_XCP_CHANNEL != 0)
    hdl->canfd[0] = maby_canfd_create(0, hdl, MABY_CONFIG_BAUD(TGTSYS_CONFIG_CAN0));
    if (hdl->canfd[0] == NULL) return MABY_ERR;
#endif
#if MABY_CONFIG_ENABLED(TGTSYS_CONFIG_CAN1) && MABY_CONFIG_CANFD(TGTSYS_CONFIG_CAN1) && (MABY_MODEL_XCP_CHANNEL != 1)
    hdl->canfd[1] = maby_canfd_create(1, hdl, MABY_CONFIG_BAUD(TGTSYS_CONFIG_CAN1));
    if (hdl->canfd[1] == NULL) return MABY_ERR;
#endif
#if MABY_CONFIG_ENABLED(TGTSYS_CONFIG_CAN2) && MABY_CONFIG_CANFD(TGTSYS_CONFIG_CAN2) && (MABY_MODEL_XCP_CHANNEL != 2)
    hdl->canfd[2] = maby_canfd_create(2, hdl, MABY_CONFIG_BAUD(TGTSYS_CONFIG_CAN2));
    if (hdl->canfd[2] == NULL) return MABY_ERR;
#endif
#if MABY_CONFIG_ENABLED(TGTSYS_CONFIG_CAN3) && MABY_CONFIG_CANFD(TGTSYS_CONFIG_CAN3) && (MABY_MODEL_XCP_CHANNEL != 3)
    hdl->canfd[3] = maby_canfd_create(3, hdl, MABY_CONFIG_BAUD(TGTSYS_CONFIG_CAN3));
    if (hdl->canfd[3] == NULL) return MABY_ERR;
#endif
#if MABY_CONFIG_ENABLED(TGTSYS_CONFIG_CAN4) && MABY_CONFIG_CANFD(TGTSYS_CONFIG_CAN4) && (MABY_MODEL_XCP_CHANNEL != 4)
    hdl->canfd[4] = maby_canfd_create(4, hdl, MABY_CONFIG_BAUD(TGTSYS_CONFIG_CAN4));
    if (hdl->canfd[4] == NULL) return MABY_ERR;
#endif
#if MABY_CONFIG_ENABLED(TGTSYS_CONFIG_CAN5) && MABY_CONFIG_CANFD(TGTSYS_CONFIG_CAN5) && (MABY_MODEL_XCP_CHANNEL != 5)
    hdl->canfd[5] = maby_canfd_create(5, hdl, MABY_CONFIG_BAUD(TGTSYS_CONFIG_CAN5));
    if (hdl->canfd[5] == NULL) return MABY_ERR;
#endif
#if MABY_CONFIG_ENABLED(TGTSYS_CONFIG_CAN6) && MABY_CONFIG_CANFD(TGTSYS_CONFIG_CAN6) && (MABY_MODEL_XCP_CHANNEL != 6)
    hdl->canfd[6] = maby_canfd_create(6, hdl, MABY_CONFIG_BAUD(TGTSYS_CONFIG_CAN6));
    if (hdl->canfd[6] == NULL) return MABY_ERR;
#endif
#if MABY_CONFIG_ENABLED(TGTSYS_CONFIG_CAN7) && MABY_CONFIG_CANFD(TGTSYS_CONFIG_CAN7) && (MABY_MODEL_XCP_CHANNEL != 7)
    hdl->canfd[7] = maby_canfd_create(7, hdl, MABY_CONFIG_BAUD(TGTSYS_CONFIG_CAN7));
    if (hdl->canfd[7] == NULL) return MABY_ERR;
#endif
    return MABY_OK;
}

static void maby_engine_model_can_close(MABY* hdl) {
    for (unsigned int i = 0; i < MABY_MODEL_CAN_CHANNELS; i++) {
        if (hdl->can[i] != NULL) {
            maby_can_free(hdl->can[i]);
            hdl->can[i] = NULL;
        }
        if (hdl->canfd[i] != NULL) {
            maby_canfd_free(hdl->canfd[i]);
            hdl->canfd[i] = NULL;
        }
    }
}

MABY_RET maby_engine_model_start(MABY* hdl) {
    if (hdl == NULL || hdl->thread_hdl != NULL) goto err_1;

    if (maby_tim_init(MABY_TIM_RESOLUTION_NS) == MABY_ERR) goto err_1;

    hdl->can_shm_hdl = maby_shm_create(1, shm_orga_get_size());
    MABY_PRINT(MABY_LOG_DEBUG, "Shared Memory size: %ld", shm_orga_get_size());
    if (hdl->can_shm_hdl == NULL) goto err_1;
    shm_orga_set(maby_shm_get(hdl->can_shm_hdl));

    hdl->can_ipc_hdl = maby_ipc_create(MABY_IPC_LINE_CORE0_CORE2, MABY_IPC_MASTER);
    if (hdl->can_ipc_hdl == NULL) goto err_2;

    if (maby_ipc_sync(hdl->can_ipc_hdl) == MABY_ERR) goto err_ipc_can;

    hdl->eth_ipc_hdl = maby_ipc_create(MABY_IPC_LINE_CORE0_CORE3, MABY_IPC_MASTER);
    if (hdl->eth_ipc_hdl == NULL) goto err_ipc_can;

    if (maby_ipc_sync(hdl->eth_ipc_hdl) == MABY_ERR) goto err_ipc_eth;
     
    if (maby_engine_model_can_open(hdl) == MABY_ERR) goto err_can;
 
    hdl->xcp = maby_xcp_create(MABY_MODEL_XCP_CHANNEL, hdl);
    if (hdl->xcp == NULL) goto err_can;

    model_initialize();

    uint64_t step_ns = (uint64_t)(model_M->Timing.stepSize0 * 1e9 + 0.5);
    if (step_ns != MABY_STEP_NS) {
        MABY_PRINT(MABY_LOG_ERROR, "model step size %u us does not match MABY_STEP_NS %u us, set Fixed-step size in Simulink",
                   (unsigned)(step_ns / 1000u), (unsigned)(MABY_STEP_NS / 1000u));
        goto err_3;
    }

    hdl->perf_mon_hdl = maby_perf_mon_create(&shm_orga_get()->perf_mon, MABY_PERF_MON_MODEL);
    if (hdl->perf_mon_hdl == NULL) goto err_3;

    hdl->tick_sem = maby_sem_create(0);
    if (hdl->tick_sem == NULL) goto err_4;

    hdl->thread_hdl = maby_thread_create(4096, 80, maby_engine_model_task, hdl);
    if (hdl->thread_hdl == NULL) goto err_5;

    hdl->tick_isr = maby_isr_attach(MABY_ISR_TYPE_TIMER, hdl->tick_sem, (void*)(uintptr_t)(MABY_STEP_NS / 1000u),
                                    hdl->perf_mon_hdl);
    if (hdl->tick_isr == NULL) goto err_6;

    return MABY_OK;

err_6:
    maby_thread_destroy(hdl->thread_hdl);
    hdl->thread_hdl = NULL;
err_5:
    maby_sem_free(hdl->tick_sem);
    hdl->tick_sem = NULL;
err_4:
    maby_perf_mon_free(hdl->perf_mon_hdl);
    hdl->perf_mon_hdl = NULL;
err_3:
    model_terminate();
    maby_xcp_free(hdl->xcp);
    hdl->xcp = NULL;
err_can:
    maby_engine_model_can_close(hdl);
err_ipc_eth:
    maby_ipc_free(hdl->eth_ipc_hdl);
    hdl->eth_ipc_hdl = NULL;
err_ipc_can:
    maby_ipc_free(hdl->can_ipc_hdl);
    hdl->can_ipc_hdl = NULL;
err_2:
    shm_orga_set(NULL);
    maby_shm_destroy(hdl->can_shm_hdl);
err_1:
    return MABY_ERR;
}

MABY_RET maby_engine_model_stop(MABY* hdl) {
    if (hdl == NULL || hdl->thread_hdl == NULL) {
        return MABY_ERR;
    }

    if (hdl->tick_isr != NULL) {
        maby_isr_detach(hdl->tick_isr);
        hdl->tick_isr = NULL;
    }

    MABY_RET ret = maby_thread_destroy(hdl->thread_hdl);
    hdl->thread_hdl = NULL;

    model_terminate();

    if (hdl->xcp != NULL) {
        maby_xcp_free(hdl->xcp);
        hdl->xcp = NULL;
    }

    maby_engine_model_can_close(hdl);

    if (hdl->tick_sem != NULL) {
        maby_sem_free(hdl->tick_sem);
        hdl->tick_sem = NULL;
    }

    if (hdl->perf_mon_hdl != NULL) {
        maby_perf_mon_free(hdl->perf_mon_hdl);
        hdl->perf_mon_hdl = NULL;
    }

    if (hdl->can_ipc_hdl != NULL) {
        maby_ipc_free(hdl->can_ipc_hdl);
        hdl->can_ipc_hdl = NULL;
    }

    if (hdl->eth_ipc_hdl != NULL) {
        maby_ipc_free(hdl->eth_ipc_hdl);
        hdl->eth_ipc_hdl = NULL;
    }

    if (hdl->can_shm_hdl != NULL) {
        shm_orga_set(NULL);
        maby_shm_destroy(hdl->can_shm_hdl);
        hdl->can_shm_hdl = NULL;
    }

    return ret;
}

/*---------------------------------------------------------------------------*/



void* maby_engine_model_task(MABY_THREAD_HDL* self, void* args) {
    MABY* hdl = args;

    while (maby_thread_alive(self)) {
        if (maby_sem_timed_wait(hdl->tick_sem, MABY_MODEL_POLL_MS) != MABY_OK) {
            continue;
        }

        uint64_t t0 = maby_tim_get();
        maby_perf_mon_update(hdl->perf_mon_hdl, MABY_PERF_MON_MTJ, t0);     /* Delta zu MIET */
        maby_perf_mon_update(hdl->perf_mon_hdl, MABY_PERF_MON_MCI, t0);     /* Delta zum letzten Zyklus */

        model_step();
        maby_xcp_event(hdl->xcp);
        maby_perf_mon_update(hdl->perf_mon_hdl, MABY_PERF_MON_MET, maby_tim_get());     /* Delta zu MTJ */

        maby_ipc_notify(hdl->can_ipc_hdl, MABY_IPC_MSG_CORE0_CAN);
        maby_ipc_notify(hdl->eth_ipc_hdl, MABY_IPC_MSG_CORE0_ETH);
        maby_perf_mon_update(hdl->perf_mon_hdl, MABY_PERF_MON_MXET, maby_tim_get());    /* Delta zu MTJ */

    }

    return NULL;
}
