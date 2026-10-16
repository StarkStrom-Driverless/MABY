#include "sl_maby_adc_channel.h"

void sl_maby_adc_channel_init(uint8_t core, uint8_t channel, uint8_t* result) {
    maby_adc_channel_init(core, channel);

    *result = 1;
}

uint16_t sl_maby_adc_channel_update(uint8_t core, uint8_t channel) {
    uint16_t value = 0;

    maby_adc_channel_update(core, channel, &value);

    return value;
}

void sl_maby_adc_channel_destroy(uint8_t core, uint8_t channel) {
    maby_adc_channel_destroy(core, channel);
}
