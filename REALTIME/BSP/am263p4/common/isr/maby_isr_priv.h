#ifndef _MABY_ISR_PRIV_H_
#define _MABY_ISR_PRIV_H_

#include "maby_isr.h"

#include <stdbool.h>
#include <kernel/dpl/HwiP.h>

#define MABY_ISR_TIMER_PRIORITY 1u
#define MABY_ISR_MCAN_PRIORITY  2u


struct MABY_ISR_HDL {
    MABY_ISR_TYPE type;
    MABY_SEM_HDL* sem;
    void* args;
    MABY_PERF_MON_HDL* perf;
    MABY_PMU_HDL* pmu;
    MABY_PERF_MON_STATICS_T stat;
    HwiP_Object hwi;
    bool hwi_active;
};


MABY_RET maby_isr_timer_start(MABY_ISR_HDL* hdl);
void maby_isr_timer_stop(MABY_ISR_HDL* hdl);

MABY_RET maby_isr_mcan_start(MABY_ISR_HDL* hdl);
void maby_isr_mcan_stop(MABY_ISR_HDL* hdl);

#endif
