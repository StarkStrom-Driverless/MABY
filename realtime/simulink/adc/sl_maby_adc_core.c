#include "sl_maby_adc_core.h"

void sl_maby_adc_core_init(uint8_t core, uint16_t prescaler, uint8_t* result) {
    maby_adc_core_init(core, prescaler);

    *result = 1;
}

void sl_maby_adc_core_update(uint8_t core) {
    maby_adc_core_update(core);
}

void sl_maby_adc_core_destroy(uint8_t core) {
    maby_adc_core_destroy(core);
}
