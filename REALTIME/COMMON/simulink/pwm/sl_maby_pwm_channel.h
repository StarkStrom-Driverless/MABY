#ifndef _SL_MABY_PWM_CHANNEL_H_
#define _SL_MABY_PWM_CHANNEL_H_

#include <stdint.h>

#include "maby_pwm.h"

void sl_maby_pwm_channel_init(uint8_t core, uint8_t channel, uint8_t* result);
void sl_maby_pwm_channel_update(uint8_t core, uint8_t channel, double value);
void sl_maby_pwm_channel_destroy(uint8_t core, uint8_t channel);

#endif
