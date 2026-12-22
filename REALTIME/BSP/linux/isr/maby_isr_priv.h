#ifndef _MABY_ISR_PRIV_H_
#define _MABY_ISR_PRIV_H_

#include "maby_isr.h"
#include "maby_thread.h"
#include "maby_can_ll.h"
#include "maby_canfd_ll.h"

#define MABY_ISR_PRIO       11
#define MABY_ISR_TIMER_PRIO 81
#define MABY_ISR_STACK      4096


struct MABY_ISR_HDL {
    MABY_ISR_TYPE type;
    MABY_THREAD_HDL* thread;
    MABY_SEM_HDL* sem;
    void* args;
    MABY_PERF_MON_HDL* perf;
    MABY_PMU_HDL* pmu;
    MABY_PERF_MON_STATICS_T stat;
};


int maby_can_ll_get_fd(MABY_CAN_LL_HDL* hdl);
int maby_canfd_ll_get_fd(MABY_CANFD_LL_HDL* hdl);

void* maby_isr_poll_fd(MABY_THREAD_HDL* self, MABY_ISR_HDL* hdl, int fd);


void* maby_isr_mcan0_task(MABY_THREAD_HDL* self, void* args);
void* maby_isr_mcan1_task(MABY_THREAD_HDL* self, void* args);
void* maby_isr_mcan2_task(MABY_THREAD_HDL* self, void* args);
void* maby_isr_mcan3_task(MABY_THREAD_HDL* self, void* args);
void* maby_isr_mcan4_task(MABY_THREAD_HDL* self, void* args);
void* maby_isr_mcan5_task(MABY_THREAD_HDL* self, void* args);
void* maby_isr_mcan6_task(MABY_THREAD_HDL* self, void* args);
void* maby_isr_mcan7_task(MABY_THREAD_HDL* self, void* args);


void* maby_isr_mcanfd0_task(MABY_THREAD_HDL* self, void* args);
void* maby_isr_mcanfd1_task(MABY_THREAD_HDL* self, void* args);
void* maby_isr_mcanfd2_task(MABY_THREAD_HDL* self, void* args);
void* maby_isr_mcanfd3_task(MABY_THREAD_HDL* self, void* args);
void* maby_isr_mcanfd4_task(MABY_THREAD_HDL* self, void* args);
void* maby_isr_mcanfd5_task(MABY_THREAD_HDL* self, void* args);
void* maby_isr_mcanfd6_task(MABY_THREAD_HDL* self, void* args);
void* maby_isr_mcanfd7_task(MABY_THREAD_HDL* self, void* args);

void* maby_isr_timer_task(MABY_THREAD_HDL* self, void* args);


#endif
