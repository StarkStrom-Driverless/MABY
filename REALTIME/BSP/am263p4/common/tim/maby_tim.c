#include "maby_tim.h"
#include "ti_drivers_config.h"
#include <drivers/rti.h>
#include <drivers/hw_include/hw_types.h>
#include <drivers/hw_include/cslr_rti.h>
#include <drivers/hw_include/cslr_soc.h>
#include <kernel/dpl/HwiP.h>

#include <stdbool.h>

#define MABY_TIM_BASE_ADDR CSL_RTI4_U_BASE
#define MABY_TIM_OWNER (CONFIG_RTI_MABY_TIM_BASE_ADDR == MABY_TIM_BASE_ADDR)
#define MABY_TIM_CLK_NS (1000000000u / CONFIG_RTI_MABY_TIM_INPUT_CLK_HZ)

static uint32_t g_tim_resolution_ns = 0;
static uint32_t g_tim_last = 0;
static uint32_t g_tim_high = 0;

static uint32_t maby_tim_read(void) {
    return HW_RD_REG32(MABY_TIM_BASE_ADDR + CSL_RTI_RTIFRC1);
}

static MABY_RET maby_tim_start(uint32_t resolution_ns) {
    uint32_t prescaler = resolution_ns / MABY_TIM_CLK_NS - 1u;

    if (RTI_counterConfigure(MABY_TIM_BASE_ADDR, RTI_TMR_CNT_BLK_INDEX_1, RTI_TMR_CLK_SRC_COUNTER, RTI_TMR_NTU_0,
                             prescaler) != SystemP_SUCCESS) return MABY_ERR;
    if (RTI_counterEnable(MABY_TIM_BASE_ADDR, RTI_TMR_CNT_BLK_INDEX_1) != SystemP_SUCCESS) return MABY_ERR;

    return MABY_OK;
}

static bool maby_tim_running(uint32_t resolution_ns) {
    return HW_RD_FIELD32(MABY_TIM_BASE_ADDR + CSL_RTI_RTIGCTRL, CSL_RTI_RTIGCTRL_CNT1EN) != 0u &&
           HW_RD_REG32(MABY_TIM_BASE_ADDR + CSL_RTI_RTICPUC1) == resolution_ns / MABY_TIM_CLK_NS - 1u;
}

MABY_RET maby_tim_init(uint32_t resolution_ns) {
    if (resolution_ns < 2u * MABY_TIM_CLK_NS || (resolution_ns % MABY_TIM_CLK_NS) != 0) return MABY_ERR;
    if (resolution_ns == g_tim_resolution_ns) return MABY_OK;

    if (RTI_counterEnable(CONFIG_RTI_MABY_TIM_BASE_ADDR, RTI_TMR_CNT_BLK_INDEX_0) != SystemP_SUCCESS) return MABY_ERR;

    if (MABY_TIM_OWNER && maby_tim_start(resolution_ns) != MABY_OK) return MABY_ERR;
    if (!maby_tim_running(resolution_ns)) return MABY_ERR;

    uintptr_t key = HwiP_disable();

    g_tim_resolution_ns = resolution_ns;
    g_tim_last = maby_tim_read();
    g_tim_high = 0;

    HwiP_restore(key);

    return MABY_OK;
}

uint32_t maby_tim_resolution_ns(void) {
    return g_tim_resolution_ns;
}

uint64_t maby_tim_get(void) {
    uintptr_t key = HwiP_disable();

    uint32_t now = maby_tim_read();
    if (now < g_tim_last) g_tim_high++;
    g_tim_last = now;

    uint64_t value = ((uint64_t)g_tim_high << 32) | now;

    HwiP_restore(key);

    return value;
}
