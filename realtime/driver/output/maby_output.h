#ifndef _MABY_OUTPUT_H_
#define _MABY_OUTPUT_H_

#include <stdint.h>
#include <stdbool.h>

typedef int16_t maby_pin_id_t;

#define PIN(bank, id) (((bank) << 4) | (id))
#define BANK(pin_id) ((pin_id) >> 4)
#define ID(pin_id) ((pin_id) & 0x0F)

int32_t maby_output_init(maby_pin_id_t pin_id);

void maby_output_write(maby_pin_id_t pin_id, bool state);

#endif
