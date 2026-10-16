#include "maby_output.h"

MABY_RET maby_output_create(MABY_PIN pin_id) {
    (void) pin_id;
    return (MABY_RET)0;
}

void maby_output_write(MABY_PIN pin_id, bool state) {
    (void) pin_id;
    (void) state;
}

MABY_RET maby_output_destroy(MABY_PIN pin_id) {
    (void) pin_id;
    return MABY_OK;
}
