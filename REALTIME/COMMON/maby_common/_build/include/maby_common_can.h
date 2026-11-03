#ifndef _MABY_COMMON_CAN_H_
#define _MABY_COMMON_CAN_H_

#include <stdint.h>

#define MABY_CAN_MAX_DLEN    8u
#define MABY_CANFD_MAX_DLEN  64u

#define MABY_CANFD_FLAG_BRS  0x01u
#define MABY_CANFD_FLAG_ESI  0x02u

typedef struct {
    uint32_t id;
    uint8_t len;
    uint8_t data[MABY_CAN_MAX_DLEN];
    uint32_t timestamp;
}MABY_CAN_FRAME;

typedef struct {
    uint32_t id;
    uint8_t len;
    uint8_t flags;
    uint8_t data[MABY_CANFD_MAX_DLEN];
    uint32_t timestamp;
}MABY_CANFD_FRAME;

#endif
