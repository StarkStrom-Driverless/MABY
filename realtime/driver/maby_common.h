#ifndef _COMMON_H_
#define _COMMON_H_

#include <stdint.h>


typedef int16_t MABY_PIN;
typedef int32_t MABY_RET;

#define MABY_OK 0
#define MABY_ERR -1
#define MABY_TIMEOUT -2

#define PIN(bank, id) (((bank) << 4) | (id))
#define BANK(pin_id) ((pin_id) >> 4)
#define ID(pin_id) ((pin_id) & 0x0F)

#endif