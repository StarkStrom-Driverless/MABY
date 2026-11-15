#include "maby_tim.h"
#include "maby_isr.h"

#include "ti_drivers_config.h"
#include <drivers/rti.h>
#include <kernel/dpl/HwiP.h>


#define MABY_ISR_TIMER_TICKS_PER_US (CONFIG_RTI_MABY_TIM_CNTR0_OUTPUT_CLK_HZ / 1000000u)
#define MABY_ISR_TIMER_PRIORITY     1u


struct MABY_ISR_HDL {
    MABY_ISR_TYPE type;
    MABY_SEM_HDL* sem;
    void* args;
    MABY_PERF_MON_HDL* perf;
    HwiP_Object hwi;
    bool hwi_active;
};

static void maby_isr_timer(void* args) {
    MABY_ISR_HDL* hdl = (MABY_ISR_HDL*)args;

    RTI_intStatusClear(CONFIG_RTI_MABY_TIM_BASE_ADDR, RTI_TMR_INT_INT0_FLAG);

    maby_perf_mon_update(hdl->perf, MABY_PERF_MON_MIET, maby_tim_get());
    maby_sem_post(hdl->sem);
}

MABY_RET maby_isr_timer_start(MABY_ISR_HDL* hdl) {
    uint32_t period_us = (uint32_t)(uintptr_t)hdl->args;
    if (period_us == 0) return MABY_ERR;

    uint32_t period = period_us * MABY_ISR_TIMER_TICKS_PER_US;

    uint32_t low, now;
    if (RTI_counterGet(CONFIG_RTI_MABY_TIM_BASE_ADDR, RTI_TMR_CNT_BLK_INDEX_0, &low, &now) != SystemP_SUCCESS) return MABY_ERR;

    if (RTI_compareEventConfig(CONFIG_RTI_MABY_TIM_BASE_ADDR, RTI_TMR_CMP_BLK_INDEX_0, RTI_TMR_CNT_BLK_INDEX_0,
                               now + period, period) != SystemP_SUCCESS) return MABY_ERR;

    RTI_intStatusClear(CONFIG_RTI_MABY_TIM_BASE_ADDR, RTI_TMR_INT_INT0_FLAG);

    HwiP_Params params;
    HwiP_Params_init(&params);
    params.intNum = CONFIG_RTI_MABY_TIM_INT_NUM_EVENT0;
    params.callback = maby_isr_timer;
    params.args = hdl;
    params.isPulse = 1;
    params.priority = MABY_ISR_TIMER_PRIORITY;

    if (HwiP_construct(&hdl->hwi, &params) != SystemP_SUCCESS) return MABY_ERR;
    hdl->hwi_active = true;

    if (RTI_intEnable(CONFIG_RTI_MABY_TIM_BASE_ADDR, RTI_TMR_INT_INT0_FLAG) != SystemP_SUCCESS) return MABY_ERR;

    return MABY_OK;
}

void maby_isr_timer_stop(MABY_ISR_HDL* hdl) {
    RTI_intDisable(CONFIG_RTI_MABY_TIM_BASE_ADDR, RTI_TMR_INT_INT0_FLAG);
    RTI_intStatusClear(CONFIG_RTI_MABY_TIM_BASE_ADDR, RTI_TMR_INT_INT0_FLAG);

    if (hdl->hwi_active) {
        HwiP_destruct(&hdl->hwi);
        hdl->hwi_active = false;
    }
}
