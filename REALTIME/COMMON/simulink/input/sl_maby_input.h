#ifndef _SL_MABY_INPUT_H_
#define _SL_MABY_INPUT_H_

#include <stdint.h>
#include <stdbool.h>

#include "maby_input.h"

void sl_maby_input_create(char bank, uint8_t id, uint8_t* result);
void sl_maby_input_destroy(char bank, uint8_t id);
bool sl_maby_input_read(char bank, uint8_t id);


#endif
