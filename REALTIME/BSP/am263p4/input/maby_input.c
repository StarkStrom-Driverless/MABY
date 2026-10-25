#include "maby_input.h"

MABY_RET maby_input_create(MABY_PIN pin_id) {
    (void) pin_id;
    return (MABY_RET)0;
}

void maby_input_read(MABY_PIN pin_id, bool* state) {
    (void) pin_id;
    (void) state;
}

MABY_RET maby_input_destroy(MABY_PIN pin_id) {
    (void) pin_id;
    return MABY_OK;
}
