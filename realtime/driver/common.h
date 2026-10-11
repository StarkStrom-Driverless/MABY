#ifndef _COMMON_H_
#define _COMMON_H_

#include <stdint.h>

typedef int16_t maby_pin_id_t;

#define PIN(bank, id) (((bank) << 4) | (id))
#define BANK(pin_id) ((pin_id) >> 4)
#define ID(pin_id) ((pin_id) & 0x0F)

#endif