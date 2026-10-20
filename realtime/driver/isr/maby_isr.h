#ifndef _MABY_ISR_H_
#define _MABY_ISR_H_

#include "maby_thread.h"
#include "maby_shm.h"
#include "maby_common.h"

#define MABY_ISR_CORE2_IPC   0
#define MABY_ISR_CORE2_MCAN0 1
#define MABY_ISR_CORE2_MCAN1 2
#define MABY_ISR_CORE2_MCAN2 3
#define MABY_ISR_CORE2_MCAN3 4
#define MABY_ISR_CORE2_MCAN4 5
#define MABY_ISR_CORE2_MCAN5 6
#define MABY_ISR_CORE2_MCAN6 7

extern void* g_maby_isr_registry[8];

typedef struct {
    MABY_THREAD_HDL* thread;
}MABY_ISR_HDL;

MABY_RET maby_isr_attach(void(*func)(void), uint32_t id);
MABY_RET maby_isr_detech(uint32_t id);

#endif