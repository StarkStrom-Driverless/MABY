#ifndef _MODEL_H_
#define _MODEL_H_

#include "maby_thread.h"
#include "maby_sem.h"
#include "maby_isr.h"
#include "maby_common.h"
#include "maby_ipc.h"
#include "maby_shm.h"
#include "maby_perf_mon.h"
#include "maby_pmu.h"
#include "maby_can.h"
#include "maby_canfd.h"
#include "maby_xcp.h"
#include "maby_cli.h"
#include "maby_flash.h"
#include "maby_boot.h"

#define MABY_STEP_NS 2000000ull
#define MABY_MODEL_CAN_CHANNELS 8u
#define MABY_MODEL_XCP_CHANNEL 6u

typedef struct MABY {
    MABY_THREAD_HDL* thread_hdl;
    MABY_ISR_HDL* tick_isr;
    MABY_SEM_HDL* tick_sem;
    MABY_IPC_HDL* can_ipc_hdl;
    MABY_IPC_HDL* eth_ipc_hdl;
    MABY_SHM_HDL* can_shm_hdl;
    MABY_PERF_MON_HDL* perf_mon_hdl;
    MABY_PMU_HDL* pmu;
    MABY_XCP_HDL* xcp;
    MABY_FLASH_HDL* flash;
    MABY_BOOT_HDL* boot;
    MABY_CLI_HDL* cli_hdl;
    MABY_SEM_HDL* quit_sem;
}MABY;

MABY* maby_engine_model_create_hdl(void);
MABY_RET maby_engine_model_start(MABY* hdl);
MABY_RET maby_engine_model_stop(MABY* hdl);
void maby_engine_model_destroy_hdl(MABY* hdl);
void* maby_engine_model_task(MABY_THREAD_HDL* self, void* args);


#endif
