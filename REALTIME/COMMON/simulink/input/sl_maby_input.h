#ifndef _SL_MABY_INPUT_H_
#define _SL_MABY_INPUT_H_

#include <stdint.h>
#include <stdbool.h>

#include "maby_input.h"

void sl_maby_input_create(uint16_t pin, uint8_t* result);
void sl_maby_input_destroy(uint16_t pin);
bool sl_maby_input_read(uint16_t pin);


#endif
