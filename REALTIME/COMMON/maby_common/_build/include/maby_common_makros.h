#ifndef _MABY_COMMON_MAKROS_H_
#define _MABY_COMMON_MAKROS_H_

#include <stdint.h>
#include <stdbool.h>


typedef int16_t MABY_PIN;
typedef int32_t MABY_RET;

#define MABY_OK 0
#define MABY_ERR -1
#define MABY_TIMEOUT -2

#define PIN(bank, id) (((bank - 'A') << 8) | (id))
#define GPIO(bank, id) (((bank) << 8)| (id))
#define BANK(pin_id) ((pin_id) >> 8)
#define ID(pin_id) ((pin_id) & 0xFF)

#endif