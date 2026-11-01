#ifndef _MABY_CAN_H_
#define _MABY_CAN_H_

#include "maby_common.h"

typedef struct {
    uint32_t id;
    uint8_t len;
    uint8_t data[8];
    uint32_t timestamp;
}MABY_CAN_FRAME;

#define MABY_CAN_NOT_SUPPORTED -1


MABY_RET maby_can_read_frame(void* args, MABY_CAN_FRAME* frame);
MABY_RET maby_can_write_frame(void* args, const MABY_CAN_FRAME* frame);
int32_t maby_can_get_received_frames(void* args);
MABY_RET maby_can_set_baudrate(uint8_t channel, uint32_t baudrate);

#endif
