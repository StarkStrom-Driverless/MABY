#ifndef _MABY_CAN_LL_H_
#define _MABY_CAN_LL_H_

#include "maby_common.h"

#define MABY_CAN_LL_NOT_SUPPORTED -1
#define MABY_CAN_LL_NUM_CHANNELS 6u
#define MABY_CAN_LL_DEFAULT_BAUDRATE 1000000u

MABY_RET maby_can_ll_init(uint8_t channel, uint32_t baudrate);
MABY_RET maby_can_ll_start(uint8_t channel);
MABY_RET maby_can_ll_stop(uint8_t channel);


MABY_RET maby_can_ll_read_frame(void* args, MABY_CAN_FRAME* frame);
MABY_RET maby_can_ll_write_frame(void* args, const MABY_CAN_FRAME* frame);
int32_t maby_can_ll_get_received_frames(void* args);
MABY_RET maby_can_ll_set_baudrate(uint8_t channel, uint32_t baudrate);

#endif
