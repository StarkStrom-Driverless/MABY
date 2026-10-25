#include "sl_maby_output.h"

void sl_maby_output_create(char bank, uint8_t id, uint8_t* result) {
    MABY_PIN pin_id = PIN(bank, id);

    maby_output_create(pin_id);

    *result = 1;
}

void sl_maby_output_destroy(char bank, uint8_t id) {
    MABY_PIN pin_id = PIN(bank, id);

    maby_output_destroy(pin_id);
}

void sl_maby_output_write(char bank, uint8_t id, bool state) {
    MABY_PIN pin_id = PIN(bank, id);

    maby_output_write(pin_id, state);
}