#ifndef _MABY_PINMUX_H_
#define _MABY_PINMUX_H_

#include "maby_common.h"
#include <drivers/pinmux.h>

#define MABY_PINMUX_GPIO_CORES 4u
#define MABY_PINMUX_GPIO_PINS  139u
#define MABY_PINMUX_EPWMS      16u

MABY_RET maby_pinmux_gpio(MABY_PIN pin_id, uint32_t pull);
MABY_RET maby_pinmux_epwm(uint32_t epwm, uint8_t channel);

#endif
