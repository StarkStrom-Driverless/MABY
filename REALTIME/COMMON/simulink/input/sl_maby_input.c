#include "sl_maby_input.h"

void sl_maby_input_create(char bank, uint8_t id, uint8_t* result) {
    MABY_PIN pin_id = PIN(bank, id);

    maby_input_create(pin_id);

    *result = 1;
}

void sl_maby_input_destroy(char bank, uint8_t id) {
    MABY_PIN pin_id = PIN(bank, id);

    maby_input_destroy(pin_id);
}

bool sl_maby_input_read(char bank, uint8_t id) {
    MABY_PIN pin_id = PIN(bank, id);
    bool state = false;

    maby_input_read(pin_id, &state);

    return state;
}
