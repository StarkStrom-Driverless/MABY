#ifndef _SL_MABY_OUTPUT_H_
#define _SL_MABY_OUTPUT_H_

#include <stdint.h>
#include <stdbool.h>

#include "maby_output.h"

void sl_maby_output_create(char bank, uint8_t id, uint8_t* result);
void sl_maby_output_destroy(char bank, uint8_t id);
void sl_maby_output_write(char bank, uint8_t id, bool state);

#endif