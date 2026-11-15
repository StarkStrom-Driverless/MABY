#include "maby_tim.h"
#include "ti_drivers_config.h"
#include <drivers/rti.h>
#include <drivers/hw_include/hw_types.h>
#include <drivers/hw_include/cslr_rti.h>
#include <kernel/dpl/HwiP.h>

#define MABY_TIM_TICK_NS (1000000000u / CONFIG_RTI_MABY_TIM_CNTR0_OUTPUT_CLK_HZ)
#define MABY_TIM_FRC_ADDR (CONFIG_RTI_MABY_TIM_BASE_ADDR + CSL_RTI_RTIFRC0)

static uint32_t g_tim_resolution_ns = MABY_TIM_TICK_NS;
static uint32_t g_tim_div = 1;
static uint32_t g_tim_last = 0;
static uint32_t g_tim_rem = 0;
static uint64_t g_tim_value = 0;

MABY_RET maby_tim_init(uint32_t resolution_ns) {
    if (resolution_ns == 0 || (resolution_ns % MABY_TIM_TICK_NS) != 0) return MABY_ERR;

    if (RTI_counterEnable(CONFIG_RTI_MABY_TIM_BASE_ADDR, RTI_TMR_CNT_BLK_INDEX_0) != SystemP_SUCCESS) return MABY_ERR;

    uintptr_t key = HwiP_disable();

    g_tim_resolution_ns = resolution_ns;
    g_tim_div = resolution_ns / MABY_TIM_TICK_NS;
    g_tim_last = HW_RD_REG32(MABY_TIM_FRC_ADDR);
    g_tim_rem = 0;

    HwiP_restore(key);

    return MABY_OK;
}

uint32_t maby_tim_resolution_ns(void) {
    return g_tim_resolution_ns;
}

uint64_t maby_tim_get(void) {
    uintptr_t key = HwiP_disable();

    uint32_t now = HW_RD_REG32(MABY_TIM_FRC_ADDR);
    g_tim_rem += now - g_tim_last;
    g_tim_last = now;

    uint32_t units = g_tim_rem / g_tim_div;
    g_tim_rem -= units * g_tim_div;
    g_tim_value += units;

    uint64_t value = g_tim_value;

    HwiP_restore(key);

    return value;
}
