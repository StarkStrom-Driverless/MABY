#include "sl_maby_pwm_core.h"

void sl_maby_pwm_core_init(uint8_t core, uint16_t prescaler, uint32_t max_counter, uint8_t* result) {
    maby_pwm_core_init(core, prescaler, max_counter);

    *result = 1;
}

void sl_maby_pwm_core_update(uint8_t core) {
    maby_pwm_core_update(core);
}

void sl_maby_pwm_core_destroy(uint8_t core) {
    maby_pwm_core_destroy(core);
}
