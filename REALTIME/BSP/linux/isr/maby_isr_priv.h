#ifndef _MABY_ISR_PRIV_H_
#define _MABY_ISR_PRIV_H_

#include "maby_isr.h"
#include "maby_thread.h"

#define MABY_ISR_PRIO       11
#define MABY_ISR_TIMER_PRIO 81
#define MABY_ISR_STACK      4096


extern MABY_SEM_HDL* g_maby_isr_sem[MABY_ISR_TYPE_COUNT];
extern volatile uint64_t g_maby_isr_ts[MABY_ISR_TYPE_COUNT];


void* maby_isr_poll_fd(MABY_THREAD_HDL* self, MABY_ISR_TYPE type, int fd);


void* maby_isr_mcan0_task(MABY_THREAD_HDL* self, void* args);
void* maby_isr_mcan1_task(MABY_THREAD_HDL* self, void* args);
void* maby_isr_mcan2_task(MABY_THREAD_HDL* self, void* args);
void* maby_isr_mcan3_task(MABY_THREAD_HDL* self, void* args);
void* maby_isr_mcan4_task(MABY_THREAD_HDL* self, void* args);
void* maby_isr_mcan5_task(MABY_THREAD_HDL* self, void* args);


void* maby_isr_mcanfd0_task(MABY_THREAD_HDL* self, void* args);

#endif
