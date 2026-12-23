#include "maby_pinmux.h"

#include <drivers/hw_include/cslr_soc.h>
#include <drivers/hw_include/hw_types.h>

#define PINMUX_MODE_EPWM    0u
#define PINMUX_MODE_GPIO    7u
#define PINMUX_GPIO_CORE(c) ((uint32_t)(c) << 16u)
#define PINMUX_CHECK_MASK   0x3030Fu
#define PINMUX_RETRIES      8u

static MABY_RET pinmux_set(uint32_t offset, uint32_t settings) {
    Pinmux_PerCfg_t cfg[] = {
        { offset, settings },
        { PINMUX_END, PINMUX_END }
    };

    for (uint32_t i = 0u; i < PINMUX_RETRIES; i++) {
        Pinmux_config(cfg, PINMUX_DOMAIN_ID_MAIN);
        uint32_t now = HW_RD_REG32(CSL_IOMUX_U_BASE + offset);
        if (((now ^ settings) & PINMUX_CHECK_MASK) == 0u) return MABY_OK;
    }
    return MABY_ERR;
}

MABY_RET maby_pinmux_gpio(MABY_PIN pin_id, uint32_t pull) {
    uint32_t core = (uint32_t)BANK(pin_id);
    uint32_t pin = (uint32_t)ID(pin_id);
    if (core >= MABY_PINMUX_GPIO_CORES || pin >= MABY_PINMUX_GPIO_PINS) return MABY_ERR;

    return pinmux_set(pin * 4u, PIN_MODE(PINMUX_MODE_GPIO) | pull | PIN_SLEW_RATE_LOW | PINMUX_GPIO_CORE(core));
}

MABY_RET maby_pinmux_epwm(uint32_t epwm, uint8_t channel) {
    if (epwm >= MABY_PINMUX_EPWMS || channel > 1u) return MABY_ERR;

    return pinmux_set(PIN_EPWM0_A + (epwm * 8u) + (channel * 4u),
                      PIN_MODE(PINMUX_MODE_EPWM) | PIN_PULL_DISABLE | PIN_SLEW_RATE_LOW);
}
