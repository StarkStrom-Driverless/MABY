#include "sl_maby_output.h"

void sl_maby_output_init(char bank, uint8_t id, uint8_t* result) {
    maby_pin_id_t pin_id = PIN(bank, id);

    maby_output_init(pin_id);

    *result = 1;
}

void sl_maby_output_write(char bank, uint8_t id, bool state) {
    maby_pin_id_t pin_id = PIN(bank, id);

    maby_output_write(pin_id, state);
}