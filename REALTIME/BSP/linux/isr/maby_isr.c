#include "maby_isr_priv.h"
#include "maby_mem.h"
#include "maby_tim.h"



MABY_ISR_HDL* maby_isr_attach(MABY_ISR_TYPE isr_type, MABY_SEM_HDL* sem, void* args,
                              MABY_PERF_MON_HDL* perf, MABY_PMU_HDL* pmu) {
    if (sem == NULL || isr_type >= MABY_ISR_TYPE_COUNT) goto err_1;

    MABY_ISR_HDL* hdl = (MABY_ISR_HDL*)maby_mem_calloc(sizeof(MABY_ISR_HDL));
    if (hdl == NULL) goto err_1;

    MABY_THREAD_FUNC func;
    int prio = MABY_ISR_PRIO;

    hdl->perf = perf;
    hdl->pmu = pmu;
    hdl->sem = sem;
    hdl->args = args;
    hdl->type = isr_type;

    switch (isr_type) {
        case MABY_ISR_TYPE_MCAN0: 
            func = maby_isr_mcan0_task;
            hdl->stat = MABY_PERF_MON_C0IET;
            break;
        case MABY_ISR_TYPE_MCAN1: 
            func = maby_isr_mcan1_task; 
            hdl->stat = MABY_PERF_MON_C1IET;
            break;
        case MABY_ISR_TYPE_MCAN2: 
            func = maby_isr_mcan2_task;
            hdl->stat = MABY_PERF_MON_C2IET;
            break;
        case MABY_ISR_TYPE_MCAN3: 
            func = maby_isr_mcan3_task;
            hdl->stat = MABY_PERF_MON_C3IET;
            break;
        case MABY_ISR_TYPE_MCAN4: 
            func = maby_isr_mcan4_task;
            hdl->stat = MABY_PERF_MON_C4IET;
            break;
        case MABY_ISR_TYPE_MCAN5: 
            func = maby_isr_mcan5_task;
            hdl->stat = MABY_PERF_MON_C5IET;
            break;
        case MABY_ISR_TYPE_MCAN6: 
            func = maby_isr_mcan6_task;
            hdl->stat = MABY_PERF_MON_C6IET;
            break;
        case MABY_ISR_TYPE_MCAN7: 
            func = maby_isr_mcan7_task;
            hdl->stat = MABY_PERF_MON_C7IET;
            break;

        case MABY_ISR_TYPE_MCANFD0: 
            func = maby_isr_mcanfd0_task;
            hdl->stat = MABY_PERF_MON_C0IET;
            break;
        case MABY_ISR_TYPE_MCANFD1: 
            func = maby_isr_mcanfd1_task;
            hdl->stat = MABY_PERF_MON_C1IET;
            break;
        case MABY_ISR_TYPE_MCANFD2: 
            func = maby_isr_mcanfd2_task;
            hdl->stat = MABY_PERF_MON_C2IET;
            break;
        case MABY_ISR_TYPE_MCANFD3: 
            func = maby_isr_mcanfd3_task;
            hdl->stat = MABY_PERF_MON_C3IET; 
            break;
        case MABY_ISR_TYPE_MCANFD4: 
            func = maby_isr_mcanfd4_task;
            hdl->stat = MABY_PERF_MON_C4IET; 
            break;
        case MABY_ISR_TYPE_MCANFD5: 
            func = maby_isr_mcanfd5_task;
            hdl->stat = MABY_PERF_MON_C5IET;  
            break;
        case MABY_ISR_TYPE_MCANFD6: 
            func = maby_isr_mcanfd6_task;
            hdl->stat = MABY_PERF_MON_C6IET; 
            break;
        case MABY_ISR_TYPE_MCANFD7: 
            func = maby_isr_mcanfd7_task;
            hdl->stat = MABY_PERF_MON_C7IET;
            break;

        case MABY_ISR_TYPE_TIMER:
            if ((uintptr_t)args == 0) goto err_2;
            prio = MABY_ISR_TIMER_PRIO;
            func = maby_isr_timer_task;
            hdl->stat = MABY_PERF_MON_MIET;
            break;

        default: goto err_2;
    }


    hdl->thread = maby_thread_create(MABY_ISR_STACK, prio, func, hdl);
    if (hdl->thread == NULL) goto err_2;

    return hdl;

err_2:
    maby_mem_free(hdl);
err_1:
    return NULL;
}

MABY_RET maby_isr_detach(MABY_ISR_HDL* hdl) {
    if (hdl == NULL) return MABY_ERR;

    maby_thread_destroy(hdl->thread);
    maby_mem_free(hdl);

    return MABY_OK;
}
