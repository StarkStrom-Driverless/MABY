#ifndef _MABY_ADC_H_
#define _MABY_ADC_H_

#include "maby_common.h"


MABY_RET maby_adc_create(uint8_t core, uint8_t channel);
MABY_RET maby_adc_read(uint8_t core, uint8_t channel, uint16_t* value);
MABY_RET maby_adc_free(uint8_t core, uint8_t channel);

#endif
