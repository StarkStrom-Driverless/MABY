#include "sl_maby_pwm_channel.h"

void sl_maby_pwm_channel_init(uint8_t core, uint8_t channel, uint8_t* result) {
    maby_pwm_channel_init(core, channel);

    *result = 1;
}

void sl_maby_pwm_channel_update(uint8_t core, uint8_t channel, double value) {
    maby_pwm_channel_update(core, channel, value);
}

void sl_maby_pwm_channel_destroy(uint8_t core, uint8_t channel) {
    maby_pwm_channel_destroy(core, channel);
}
