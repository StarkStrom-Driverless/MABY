#include "maby_pwm.h"
#include "../pinmux/maby_pinmux.h"

#include <drivers/epwm.h>
#include <drivers/soc.h>
#include <drivers/hw_include/cslr_soc.h>

#define EPWM_STRIDE     0x1000u
#define EPWM_CLK        200000000u
#define EPWM_MAX_PERIOD 65536u
#define EPWM_MAX_DIV    7u
#define EPWM_ADC_TRIG   15u

static uint32_t maby_pwm_base(uint32_t base) {
    return CSL_CONTROLSS_G0_EPWM0_U_BASE + (base * EPWM_STRIDE);
}

MABY_RET maby_pwm_create(uint32_t base, uint8_t channel, uint32_t frequency) {
    if (frequency == 0u || channel > 1u || base >= EPWM_ADC_TRIG) return MABY_ERR;
    uint32_t epwm = base;
    base = maby_pwm_base(epwm);

    uint32_t div = 0u;
    uint32_t period = EPWM_CLK / frequency;
    while (period > EPWM_MAX_PERIOD && div < EPWM_MAX_DIV) {
        div++;
        period = EPWM_CLK / (frequency << div);
    }
    if (period > EPWM_MAX_PERIOD || period < 2u) return MABY_ERR;

    SOC_setEpwmTbClk(epwm, FALSE);
    SOC_setEpwmGroup(epwm, 0u);
    Soc_enableEPWMHalt(epwm);

    EPWM_setClockPrescaler(base, (EPWM_ClockDivider)div, EPWM_HSCLOCK_DIVIDER_1);
    EPWM_setTimeBasePeriod(base, (uint16_t)(period - 1u));
    EPWM_setTimeBaseCounter(base, 0u);
    EPWM_disablePhaseShiftLoad(base);
    EPWM_setEmulationMode(base, EPWM_EMULATION_FREE_RUN);

    if (channel == 0u) {
        EPWM_setCounterCompareShadowLoadMode(base, EPWM_COUNTER_COMPARE_A, EPWM_COMP_LOAD_ON_CNTR_ZERO);
        EPWM_setCounterCompareValue(base, EPWM_COUNTER_COMPARE_A, 0u);
        EPWM_setActionQualifierAction(base, EPWM_AQ_OUTPUT_A, EPWM_AQ_OUTPUT_HIGH, EPWM_AQ_OUTPUT_ON_TIMEBASE_ZERO);
        EPWM_setActionQualifierAction(base, EPWM_AQ_OUTPUT_A, EPWM_AQ_OUTPUT_LOW, EPWM_AQ_OUTPUT_ON_TIMEBASE_UP_CMPA);
    } else {
        EPWM_setCounterCompareShadowLoadMode(base, EPWM_COUNTER_COMPARE_B, EPWM_COMP_LOAD_ON_CNTR_ZERO);
        EPWM_setCounterCompareValue(base, EPWM_COUNTER_COMPARE_B, 0u);
        EPWM_setActionQualifierAction(base, EPWM_AQ_OUTPUT_B, EPWM_AQ_OUTPUT_HIGH, EPWM_AQ_OUTPUT_ON_TIMEBASE_ZERO);
        EPWM_setActionQualifierAction(base, EPWM_AQ_OUTPUT_B, EPWM_AQ_OUTPUT_LOW, EPWM_AQ_OUTPUT_ON_TIMEBASE_UP_CMPB);
    }

    EPWM_setTimeBaseCounterMode(base, EPWM_COUNTER_MODE_UP);
    SOC_setEpwmTbClk(epwm, TRUE);
    return maby_pinmux_epwm(epwm, channel);
}

MABY_RET maby_pwm_update(uint32_t base, uint8_t channel, double value) {
    if (channel > 1u) return MABY_ERR;
    base = maby_pwm_base(base);

    if (value > 100.0) value = 100.0;
    if (!(value >= 0.0)) value = 0.0;

    uint32_t period = (uint32_t)EPWM_getTimeBasePeriod(base) + 1u;
    uint32_t cmp = (uint32_t)(((double)period * value) / 100.0);
    if (cmp > period) cmp = period;
    if (cmp > 0xFFFFu) cmp = 0xFFFFu;

    EPWM_setCounterCompareValue(base, (channel == 0u) ? EPWM_COUNTER_COMPARE_A : EPWM_COUNTER_COMPARE_B, (uint16_t)cmp);
    return MABY_OK;
}

MABY_RET maby_pwm_free(uint32_t base, uint8_t channel) {
    if (channel > 1u) return MABY_ERR;
    base = maby_pwm_base(base);
    EPWM_setCounterCompareValue(base, (channel == 0u) ? EPWM_COUNTER_COMPARE_A : EPWM_COUNTER_COMPARE_B, 0u);
    return MABY_OK;
}
