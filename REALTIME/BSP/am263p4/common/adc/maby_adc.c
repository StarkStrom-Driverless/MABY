#include "maby_adc.h"

#include <stdbool.h>
#include <drivers/adc.h>
#include <drivers/epwm.h>
#include <drivers/soc.h>
#include <kernel/dpl/ClockP.h>

#define ADC_STRIDE              0x1000u
#define ADC_CORES               5u
#define ADC_CHANNELS            6u
#define ADC_SAMPLE_WINDOW       16u
#define ADC_POWER_UP_US         500u
#define ADC_REF_GROUPS          3u
#define ADC_REF_SETTLE_US       800u
#define ADC_REF_MONITOR_US      1u

#define ADC_TRIG_EPWM           15u
#define ADC_TRIG_EPWM_BASE      (CSL_CONTROLSS_G0_EPWM0_U_BASE + (ADC_TRIG_EPWM * 0x1000u))
#define ADC_TRIG_EPWM_CLK_HZ    200000000u
#define ADC_TRIG_DELAY_NS       1800000u
#define ADC_TRIG_MAX_DIV        7u

typedef struct {
    bool powered;
    bool used[ADC_CHANNELS];
} MABY_ADC_CORE;

static MABY_ADC_CORE g_adc[ADC_CORES];
static bool g_adc_ref_ready[ADC_REF_GROUPS];
static bool g_adc_trig_ready = false;

static uint32_t adc_base(uint8_t core) {
    return CSL_CONTROLSS_ADC0_U_BASE + ((uint32_t)core * ADC_STRIDE);
}

static uint32_t adc_result_base(uint8_t core) {
    return CSL_CONTROLSS_ADC0_RESULT_U_BASE + ((uint32_t)core * ADC_STRIDE);
}

static bool adc_valid(uint8_t core, uint8_t channel) {
    return (core < ADC_CORES) && (channel < ADC_CHANNELS);
}

static void adc_trig_restart(void) {
    EPWM_setTimeBaseCounterMode(ADC_TRIG_EPWM_BASE, EPWM_COUNTER_MODE_STOP_FREEZE);
    EPWM_setTimeBaseCounter(ADC_TRIG_EPWM_BASE, 0u);
    EPWM_clearADCTriggerFlag(ADC_TRIG_EPWM_BASE, EPWM_SOC_A);
    EPWM_setTimeBaseCounterMode(ADC_TRIG_EPWM_BASE, EPWM_COUNTER_MODE_UP);
}

static MABY_RET adc_trig_init(void) {
    uint64_t ticks = ((uint64_t)ADC_TRIG_DELAY_NS * ADC_TRIG_EPWM_CLK_HZ) / 1000000000u;
    uint32_t div = 0u;
    while ((ticks >> div) > 0xFFFEu && div < ADC_TRIG_MAX_DIV) div++;
    uint32_t cmp = (uint32_t)(ticks >> div);
    if (cmp > 0xFFFEu || cmp == 0u) return MABY_ERR;

    SOC_setEpwmGroup(ADC_TRIG_EPWM, 0u);
    SOC_setEpwmTbClk(ADC_TRIG_EPWM, TRUE);

    uint32_t base = ADC_TRIG_EPWM_BASE;
    EPWM_setTimeBaseCounterMode(base, EPWM_COUNTER_MODE_STOP_FREEZE);
    EPWM_setEmulationMode(base, EPWM_EMULATION_FREE_RUN);
    EPWM_setClockPrescaler(base, (EPWM_ClockDivider)div, EPWM_HSCLOCK_DIVIDER_1);
    EPWM_disablePhaseShiftLoad(base);
    EPWM_setPeriodLoadMode(base, EPWM_PERIOD_DIRECT_LOAD);
    EPWM_setTimeBasePeriod(base, 0xFFFFu);
    EPWM_disableCounterCompareShadowLoadMode(base, EPWM_COUNTER_COMPARE_A);
    EPWM_setCounterCompareValue(base, EPWM_COUNTER_COMPARE_A, (uint16_t)cmp);
    EPWM_setTimeBaseCounter(base, 0u);

    EPWM_disableADCTrigger(base, EPWM_SOC_A);
    EPWM_setADCTriggerSource(base, EPWM_SOC_A, EPWM_SOC_TBCTR_U_CMPA, 0u);
    EPWM_setADCTriggerEventPrescale(base, EPWM_SOC_A, 1u);
    EPWM_clearADCTriggerFlag(base, EPWM_SOC_A);
    EPWM_enableADCTrigger(base, EPWM_SOC_A);

    g_adc_trig_ready = true;
    return MABY_OK;
}

static MABY_RET adc_ref_init(uint8_t core) {
    uint32_t group = ((uint32_t)core + 1u) / 2u;
    if (g_adc_ref_ready[group]) return MABY_OK;

    SOC_enableAdcInternalReference(core, TRUE);
    ClockP_usleep(ADC_REF_SETTLE_US);
    SOC_enableAdcReferenceMonitor(core, TRUE);
    ClockP_usleep(ADC_REF_MONITOR_US);
    if (SOC_getAdcReferenceStatus(core) != TRUE) return MABY_ERR;

    g_adc_ref_ready[group] = true;
    return MABY_OK;
}

static MABY_RET adc_core_power_up(uint8_t core) {
    if (adc_ref_init(core) != MABY_OK) return MABY_ERR;

    uint32_t base = adc_base(core);
    ADC_setPrescaler(base, ADC_CLK_DIV_3_0);
    ADC_setMode(base, ADC_RESOLUTION_12BIT, ADC_MODE_SINGLE_ENDED);
    ADC_setInterruptPulseMode(base, ADC_PULSE_END_OF_CONV);
    ADC_enableConverter(base);
    ClockP_usleep(ADC_POWER_UP_US);
    g_adc[core].powered = true;
    return MABY_OK;
}

MABY_RET maby_adc_create(uint8_t core, uint8_t channel) {
    if (!adc_valid(core, channel)) return MABY_ERR;
    if (!g_adc_trig_ready && adc_trig_init() != MABY_OK) return MABY_ERR;
    if (!g_adc[core].powered && adc_core_power_up(core) != MABY_OK) return MABY_ERR;

    uint32_t base = adc_base(core);
    ADC_setupSOC(base, (ADC_SOCNumber)channel, ADC_TRIGGER_EPWM15_SOCA, (ADC_Channel)channel, ADC_SAMPLE_WINDOW);
    ADC_setInterruptSOCTrigger(base, (ADC_SOCNumber)channel, ADC_INT_SOC_TRIGGER_NONE);
    g_adc[core].used[channel] = true;

    adc_trig_restart();
    return MABY_OK;
}

MABY_RET maby_adc_read(uint8_t core, uint8_t channel, uint16_t* value) {
    if (!adc_valid(core, channel) || value == NULL) return MABY_ERR;
    if (!g_adc[core].used[channel]) return MABY_ERR;

    *value = ADC_readResult(adc_result_base(core), (ADC_SOCNumber)channel);
    adc_trig_restart();
    return MABY_OK;
}

MABY_RET maby_adc_free(uint8_t core, uint8_t channel) {
    if (!adc_valid(core, channel)) return MABY_ERR;
    if (!g_adc[core].used[channel]) return MABY_OK;

    ADC_setupSOC(adc_base(core), (ADC_SOCNumber)channel, ADC_TRIGGER_SW_ONLY, (ADC_Channel)channel, ADC_SAMPLE_WINDOW);
    g_adc[core].used[channel] = false;

    bool any = false;
    for (uint32_t c = 0u; c < ADC_CORES; c++) {
        for (uint32_t ch = 0u; ch < ADC_CHANNELS; ch++) {
            if (g_adc[c].used[ch]) any = true;
        }
    }
    if (!any && g_adc_trig_ready) {
        EPWM_setTimeBaseCounterMode(ADC_TRIG_EPWM_BASE, EPWM_COUNTER_MODE_STOP_FREEZE);
        EPWM_disableADCTrigger(ADC_TRIG_EPWM_BASE, EPWM_SOC_A);
        g_adc_trig_ready = false;
    }
    return MABY_OK;
}
