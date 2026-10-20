#include "maby_isr.h"
#include "maby_mem.h"

void* g_maby_isr_registry[8];

MABY_RET maby_isr_attach(void(*func)(void), uint32_t id) {
    if(id > sizeof(g_maby_isr_registry)) {
        return MABY_ERR;
    }

    MABY_ISR_HDL* hdl = maby_mem_calloc(sizeof(MABY_ISR_HDL));
    if (hdl == NULL) {
        return MABY_ERR;
    }

    g_maby_isr_registry[id] = hdl;

    hdl->thread = maby_thread_create(1024, 11, func, id);
    if (hdl->thread == NULL) {
        maby_mem_free(hdl);
        return MABY_ERR;
    }

    return MABY_OK;
}

MABY_RET maby_isr_detech(uint32_t id) {
    if(id > sizeof(g_maby_isr_registry)) {
        return MABY_ERR;
    }

    MABY_ISR_HDL* hdl = g_maby_isr_registry[id];
    if (hdl == NULL) {
        return MABY_ERR;
    }

    maby_thread_destroy(hdl->thread);
    maby_mem_free(hdl);

    return MABY_OK;
}