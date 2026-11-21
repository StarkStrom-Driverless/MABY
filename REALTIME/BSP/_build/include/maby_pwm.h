#ifndef _MABY_PWM_H_
#define _MABY_PWM_H_

#include "maby_common.h"

MABY_RET maby_pwm_create(uint32_t base, uint8_t channel, uint32_t frequency);
MABY_RET maby_pwm_update(uint32_t base, uint8_t channel, double value);
MABY_RET maby_pwm_free(uint32_t base, uint8_t channel);

#endif
