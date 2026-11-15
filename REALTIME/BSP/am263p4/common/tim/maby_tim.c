#include "maby_tim.h"
#include "ti_drivers_config.h"
#include <drivers/rti.h>
#include <kernel/dpl/HwiP.h>

#define MABY_TIM_TICK_NS (1000000000u / CONFIG_RTI_MABY_TIM_CNTR0_OUTPUT_CLK_HZ)

static uint32_t g_tim_resolution_ns = MABY_TIM_TICK_NS;
static uint32_t g_tim_last = 0;
static uint64_t g_tim_value = 0;

MABY_RET maby_tim_init(uint32_t resolution_ns) {
    if (resolution_ns == 0) return MABY_ERR;

    g_tim_resolution_ns = resolution_ns;

    if (RTI_counterEnable(CONFIG_RTI_MABY_TIM_BASE_ADDR, RTI_TMR_CNT_BLK_INDEX_0) != SystemP_SUCCESS) return MABY_ERR;

    return MABY_OK;
}

uint32_t maby_tim_resolution_ns(void) {
    return g_tim_resolution_ns;
}

uint64_t maby_tim_get(void) {
    uint32_t low, high;

    uintptr_t key = HwiP_disable();

    RTI_counterGet(CONFIG_RTI_MABY_TIM_BASE_ADDR, RTI_TMR_CNT_BLK_INDEX_0, &low, &high);
    g_tim_value += (uint32_t)(high - g_tim_last);
    g_tim_last = high;

    uint64_t ticks = g_tim_value;

    HwiP_restore(key);

    return (ticks * MABY_TIM_TICK_NS) / g_tim_resolution_ns;
}
