#ifndef _MABY_PWM_H_
#define _MABY_PWM_H_

#include "maby_common.h"

MABY_RET maby_pwm_core_init(uint8_t core, uint16_t prescaler, uint32_t max_counter);
MABY_RET maby_pwm_core_update(uint8_t core);
MABY_RET maby_pwm_core_destroy(uint8_t core);

MABY_RET maby_pwm_channel_init(uint8_t core, uint8_t channel);
MABY_RET maby_pwm_channel_update(uint8_t core, uint8_t channel, double value);
MABY_RET maby_pwm_channel_destroy(uint8_t core, uint8_t channel);

#endif
