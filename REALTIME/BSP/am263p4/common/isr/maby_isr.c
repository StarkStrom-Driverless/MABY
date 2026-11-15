#include "maby_isr.h"
#include "maby_mem.h"
#include "maby_tim.h"

#include <kernel/dpl/HwiP.h>


struct MABY_ISR_HDL {
    MABY_ISR_TYPE type;
    MABY_SEM_HDL* sem;
    void* args;
    MABY_PERF_MON_HDL* perf;
    HwiP_Object hwi;
    bool hwi_active;
};


MABY_ISR_HDL* maby_isr_attach(MABY_ISR_TYPE isr_type, MABY_SEM_HDL* sem, void* args,
                              MABY_PERF_MON_HDL* perf) {
    if (isr_type >= MABY_ISR_TYPE_COUNT || sem == NULL) goto err_1;

    MABY_ISR_HDL* hdl = maby_mem_calloc(sizeof(MABY_ISR_HDL));
    if (hdl == NULL) goto err_1;

    hdl->type = isr_type;
    hdl->sem = sem;
    hdl->args = args;
    hdl->perf = perf;

    switch(isr_type) {
        case MABY_ISR_TYPE_TIMER: 
            if (maby_isr_timer_start(hdl) != MABY_OK) goto err_2;
            break;

        default: break;
    }

    return hdl;

err_2:
    maby_isr_timer_stop(hdl);
    maby_mem_free(hdl);
err_1:
    return NULL;
}

MABY_RET maby_isr_detach(MABY_ISR_HDL* hdl) {
    if (hdl == NULL) return MABY_ERR;

    switch(hdl->type) {
        case MABY_ISR_TYPE_TIMER: maby_isr_timer_stop(hdl);
        default: break;
    }

    maby_mem_free(hdl);

    return MABY_OK;
}
