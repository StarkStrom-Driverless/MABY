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

    const MABY_CLI_OPTION_NODE* node = maby_cli_next(hdl->cli_hdl, MABY_CLI_OPTION_XCP, NULL);
    if (node != NULL) {
        if (node->option.xcp.flash) {
            hdl->flash = maby_flash_create(0);
            hdl->boot = maby_boot_create(&g_maby_boot_cfg, hdl->flash);
            if (hdl->boot == NULL) MABY_PRINT(MABY_LOG_ERROR, "XCP flash disabled: boot create failed");
        }
        hdl->xcp = maby_xcp_create(node->option.xcp.channel, hdl);
        if (hdl->xcp == NULL) goto err_xcp;
    }

    model_initialize();

    node = maby_cli_next(hdl->cli_hdl, MABY_CLI_OPTION_PERF, NULL);
    if (node != NULL && !MABY_TGTCFG_PERF_MON) MABY_PRINT(MABY_LOG_WARN, "perf mon not built in, see tgtcfg.h");
    if (node != NULL && MABY_TGTCFG_PERF_MON) {
        hdl->pmu = maby_pmu_create();
        if (hdl->pmu == NULL) MABY_PRINT(MABY_LOG_ERROR, "PMU disabled: create failed");

        hdl->perf_mon_hdl = maby_perf_mon_create(&shm_orga_get()->perf_mon, MABY_PERF_MON_MODEL, hdl->cli_hdl, hdl->quit_sem, hdl->pmu);
        if (hdl->perf_mon_hdl == NULL) goto err_3;

        uint64_t step = MABY_STEP_NS / maby_tim_resolution_ns();
        maby_perf_mon_histo_config(hdl->perf_mon_hdl, MABY_PERF_MON_MCI, step);
    }
    
    hdl->tick_sem = maby_sem_create(0);
    if (hdl->tick_sem == NULL) goto err_4;

    hdl->thread_hdl = maby_thread_create(4096, 80, maby_engine_model_task, hdl);
    if (hdl->thread_hdl == NULL) goto err_5;

    hdl->tick_isr = maby_isr_attach(MABY_ISR_TYPE_TIMER, hdl->tick_sem, (void*)(uintptr_t)(MABY_STEP_NS / 1000u),
                                    hdl->perf_mon_hdl, hdl->pmu);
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
    maby_pmu_free(hdl->pmu);
    hdl->pmu = NULL;
    model_terminate();
    maby_xcp_free(hdl->xcp);
    hdl->xcp = NULL;
err_xcp:
    maby_boot_free(hdl->boot);
    hdl->boot = NULL;
    maby_flash_free(hdl->flash);
    hdl->flash = NULL;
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

    if (hdl->boot != NULL) {
        maby_boot_free(hdl->boot);
        hdl->boot = NULL;
    }

    if (hdl->flash != NULL) {
        maby_flash_free(hdl->flash);
        hdl->flash = NULL;
    }

    if (hdl->tick_sem != NULL) {
        maby_sem_free(hdl->tick_sem);
        hdl->tick_sem = NULL;
    }

    if (hdl->perf_mon_hdl != NULL) {
        maby_perf_mon_free(hdl->perf_mon_hdl);
        hdl->perf_mon_hdl = NULL;
    }

    if (hdl->pmu != NULL) {
        maby_pmu_free(hdl->pmu);
        hdl->pmu = NULL;
    }

    if (hdl->can_ipc_hdl != NULL) {
        maby_ipc_unsync(hdl->can_ipc_hdl);
        maby_ipc_free(hdl->can_ipc_hdl);
        hdl->can_ipc_hdl = NULL;
    }

    if (hdl->eth_ipc_hdl != NULL) {
        maby_ipc_unsync(hdl->eth_ipc_hdl);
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

    if (hdl->pmu != NULL) {
        maby_pmu_add(hdl->pmu, "I-Cache Misses", MABY_PMU_ICACHE_MISS);
        maby_pmu_add(hdl->pmu, "D-Cache Misses", MABY_PMU_DCACHE_MISS);
        maby_pmu_add(hdl->pmu, "L2-Cache Misses", MABY_PMU_L2_MISS);
        maby_pmu_add(hdl->pmu, "Instructions", MABY_PMU_INSTRUCTIONS);
        maby_pmu_add(hdl->pmu, "CPU Cycles", MABY_PMU_CYCLES);
        maby_perf_mon_pmu_init(hdl->perf_mon_hdl);
    }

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

        maby_ipc_notify(hdl->can_ipc_hdl, MABY_IPC_MSG_CAN, 0);
        maby_ipc_notify(hdl->eth_ipc_hdl, MABY_IPC_MSG_ETH, 0);
        maby_perf_mon_update(hdl->perf_mon_hdl, MABY_PERF_MON_MXET, maby_tim_get());    /* Delta zu MTJ */

        if (maby_pmu_end(hdl->pmu) == MABY_OK) maby_perf_mon_pmu_update(hdl->perf_mon_hdl);
    }

    return NULL;
}
