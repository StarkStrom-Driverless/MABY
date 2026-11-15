#include "maby_isr.h"
#include "maby_mem.h"

struct MABY_ISR_HDL {
    MABY_ISR_TYPE type;
    MABY_SEM_HDL* sem;
    void* args;
    MABY_PERF_MON_HDL* perf;
};

MABY_ISR_HDL* maby_isr_attach(MABY_ISR_TYPE isr_type, MABY_SEM_HDL* sem, void* args,
                              MABY_PERF_MON_HDL* perf) {
    if (isr_type >= MABY_ISR_TYPE_COUNT || sem == NULL) return NULL;

    MABY_ISR_HDL* hdl = maby_mem_calloc(sizeof(MABY_ISR_HDL));
    if (hdl == NULL) return NULL;

    hdl->type = isr_type;
    hdl->sem = sem;
    hdl->args = args;
    hdl->perf = perf;

    return hdl;
}

MABY_RET maby_isr_detach(MABY_ISR_HDL* hdl) {
    if (hdl == NULL) return MABY_ERR;

    maby_mem_free(hdl);

    return MABY_OK;
}
