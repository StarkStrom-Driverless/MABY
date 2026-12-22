#include "maby_isr_priv.h"
#include "maby_mem.h"


MABY_ISR_HDL* maby_isr_attach(MABY_ISR_TYPE isr_type, MABY_SEM_HDL* sem, void* args,
                              MABY_PERF_MON_HDL* perf, MABY_PMU_HDL* pmu) {
    if (isr_type >= MABY_ISR_TYPE_COUNT || sem == NULL) goto err_1;

    MABY_ISR_HDL* hdl = maby_mem_calloc(sizeof(MABY_ISR_HDL));
    if (hdl == NULL) goto err_1;

    hdl->type = isr_type;
    hdl->sem = sem;
    hdl->args = args;
    hdl->perf = perf;
    hdl->pmu = pmu;

    switch(isr_type) {
        case MABY_ISR_TYPE_TIMER:
            hdl->stat = MABY_PERF_MON_MIET;
            if (maby_isr_timer_start(hdl) != MABY_OK) goto err_2; 
            break;

        case MABY_ISR_TYPE_MCAN0 ... MABY_ISR_TYPE_MCAN7:
            hdl->stat = (MABY_PERF_MON_STATICS_T)(MABY_PERF_MON_C0IET + (isr_type - MABY_ISR_TYPE_MCAN0));
            if (maby_isr_mcan_start(hdl) != MABY_OK) goto err_3;
            break;

        case MABY_ISR_TYPE_MCANFD0 ... MABY_ISR_TYPE_MCANFD7:
            hdl->stat = (MABY_PERF_MON_STATICS_T)(MABY_PERF_MON_C0IET + (isr_type - MABY_ISR_TYPE_MCANFD0));
            if (maby_isr_mcan_start(hdl) != MABY_OK) goto err_3;
            break;

        default: goto err_3;

    }

    return hdl;

err_3:
    maby_isr_mcan_stop(hdl);
    maby_mem_free(hdl);
    goto err_1;
err_2:
    maby_isr_timer_stop(hdl);
    maby_mem_free(hdl);
err_1:
    return NULL;
}

MABY_RET maby_isr_detach(MABY_ISR_HDL* hdl) {
    if (hdl == NULL) return MABY_ERR;

    switch(hdl->type) {
        case MABY_ISR_TYPE_TIMER:
            maby_isr_timer_stop(hdl);
            break;

        case MABY_ISR_TYPE_MCAN0 ... MABY_ISR_TYPE_MCAN7:
        case MABY_ISR_TYPE_MCANFD0 ... MABY_ISR_TYPE_MCANFD7:
            maby_isr_mcan_stop(hdl);
            break;

        default: break;
    }

    maby_mem_free(hdl);

    return MABY_OK;
}
