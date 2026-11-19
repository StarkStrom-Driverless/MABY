#include "sl_maby_input.h"

void sl_maby_input_create(uint16_t pin, uint8_t* result) {
    maby_input_create((MABY_PIN)pin);

    *result = 1;
}

void sl_maby_input_destroy(uint16_t pin) {
    maby_input_destroy((MABY_PIN)pin);
}

bool sl_maby_input_read(uint16_t pin) {
    bool state = false;

    maby_input_read((MABY_PIN)pin, &state);

    return state;
}
