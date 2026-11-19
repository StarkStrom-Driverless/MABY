#ifndef _SL_MABY_OUTPUT_H_
#define _SL_MABY_OUTPUT_H_

#include <stdint.h>
#include <stdbool.h>

#include "maby_output.h"

void sl_maby_output_create(uint16_t pin, uint8_t* result);
void sl_maby_output_destroy(uint16_t pin);
void sl_maby_output_write(uint16_t pin, bool state);

#endif
