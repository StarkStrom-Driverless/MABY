#ifndef _SL_MABY_ADC_CORE_H_
#define _SL_MABY_ADC_CORE_H_

#include <stdint.h>

#include "maby_adc.h"

void sl_maby_adc_core_init(uint8_t core, uint16_t prescaler, uint8_t* result);
void sl_maby_adc_core_update(uint8_t core);
void sl_maby_adc_core_destroy(uint8_t core);

#endif
