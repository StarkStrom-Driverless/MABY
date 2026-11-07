#ifndef _CAN_DECODE_H_
#define _CAN_DECODE_H_

#include "can.h"

void* maby_can0_decode_task(MABY_THREAD_HDL* self, void* args);
void* maby_can1_decode_task(MABY_THREAD_HDL* self, void* args);
void* maby_can2_decode_task(MABY_THREAD_HDL* self, void* args);
void* maby_can3_decode_task(MABY_THREAD_HDL* self, void* args);
void* maby_can4_decode_task(MABY_THREAD_HDL* self, void* args);
void* maby_can5_decode_task(MABY_THREAD_HDL* self, void* args);
void* maby_can6_decode_task(MABY_THREAD_HDL* self, void* args);
void* maby_can7_decode_task(MABY_THREAD_HDL* self, void* args);

#endif