#ifndef SL_MABY_INPUT_H
#define SL_MABY_INPUT_H

#include <stdint.h>
#include <stdbool.h>

void sl_maby_input_create(uint8_t bank, uint8_t pin_num);
void sl_maby_input_read(uint8_t bank, uint8_t pin_num, bool* state);
void sl_maby_input_destroy(uint8_t bank, uint8_t pin_num);

#endif
