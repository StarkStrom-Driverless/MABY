#include "sl_maby_output.h"

void sl_maby_output_create(uint16_t pin, uint8_t* result) {
    maby_output_create((MABY_PIN)pin);

    *result = 1;
}

void sl_maby_output_destroy(uint16_t pin) {
    maby_output_destroy((MABY_PIN)pin);
}

void sl_maby_output_write(uint16_t pin, bool state) {
    maby_output_write((MABY_PIN)pin, state);
}
