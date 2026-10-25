#ifndef _SL_MABY_PWM_CORE_H_
#define _SL_MABY_PWM_CORE_H_

#include <stdint.h>

#include "maby_pwm.h"

void sl_maby_pwm_core_init(uint8_t core, uint16_t prescaler, uint32_t max_counter, uint8_t* result);
void sl_maby_pwm_core_update(uint8_t core);
void sl_maby_pwm_core_destroy(uint8_t core);

#endif
