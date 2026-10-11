#include "sl_maby_input.h"

void sl_maby_input_init(char bank, uint8_t id, uint8_t* result) {
    maby_pin_id_t pin_id = PIN(bank, id);

    maby_input_init(pin_id);

    *result = 1;
}

bool sl_maby_input_read(char bank, uint8_t id) {
    maby_pin_id_t pin_id = PIN(bank, id);
    bool state = false;

    maby_input_read(pin_id, &state);

    return state;
}
