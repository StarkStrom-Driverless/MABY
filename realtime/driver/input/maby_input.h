#ifndef _MABY_INPUT_H_
#define _MABY_INPUT_H_

#include "common.h"
#include <stdbool.h>


int32_t maby_input_init(maby_pin_id_t pin_id);
void maby_input_read(maby_pin_id_t pin_id, bool* state);

#endif
