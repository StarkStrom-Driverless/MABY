#ifndef _CAN_DECODE_H_
#define _CAN_DECODE_H_

#include "can.h"

extern void* (*const decode_cbs[MABY_CAN_NUM_DECODE])(MABY_THREAD_HDL* self, void* args);

#endif