#ifndef _MABY_INPUT_H_
#define _MABY_INPUT_H_

#include "maby_common.h"
#include <stdbool.h>


typedef enum {
    MABY_INPUT_PULL_NONE = 0,
    MABY_INPUT_PULL_UP   = 1,
    MABY_INPUT_PULL_DOWN = 2
} MABY_INPUT_PULL;

MABY_RET maby_input_create(MABY_PIN pin_id, MABY_INPUT_PULL pull);
MABY_RET maby_input_destroy(MABY_PIN pin_id);
void maby_input_read(MABY_PIN pin_id, bool* state);

#endif
