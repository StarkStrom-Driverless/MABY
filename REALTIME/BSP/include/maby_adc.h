#ifndef _MABY_ADC_H_
#define _MABY_ADC_H_

#include "maby_common.h"

MABY_RET maby_adc_core_init(uint8_t core, uint16_t prescaler);
MABY_RET maby_adc_core_update(uint8_t core);
MABY_RET maby_adc_core_destroy(uint8_t core);

MABY_RET maby_adc_channel_init(uint8_t core, uint8_t channel);
MABY_RET maby_adc_channel_update(uint8_t core, uint8_t channel, uint16_t* value);
MABY_RET maby_adc_channel_destroy(uint8_t core, uint8_t channel);

#endif
