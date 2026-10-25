#ifndef _SL_MABY_ADC_CHANNEL_H_
#define _SL_MABY_ADC_CHANNEL_H_

#include <stdint.h>

#include "maby_adc.h"

void sl_maby_adc_channel_init(uint8_t core, uint8_t channel, uint8_t* result);
uint16_t sl_maby_adc_channel_update(uint8_t core, uint8_t channel);
void sl_maby_adc_channel_destroy(uint8_t core, uint8_t channel);

#endif
