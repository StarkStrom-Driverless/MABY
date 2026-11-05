#include "maby_isr_priv.h"
#include "maby_mem.h"
#include "maby_tim.h"

#include <errno.h>
#include <stdint.h>
#include <time.h>

MABY_SEM_HDL* g_maby_isr_sem[MABY_ISR_TYPE_COUNT];
volatile uint64_t g_maby_isr_ts[MABY_ISR_TYPE_COUNT];

struct MABY_ISR_HDL {
    MABY_ISR_TYPE type;
    MABY_THREAD_HDL* thread;
};


static void* maby_isr_timer_task(MABY_THREAD_HDL* self, void* args) {
    uint64_t period_ns = (uint64_t)(uintptr_t)args * 1000u;
    struct timespec next;

    if (clock_gettime(CLOCK_MONOTONIC, &next) != 0) {
        return NULL;
    }

    while (maby_thread_alive(self)) {
        next.tv_sec  += (time_t) (period_ns / 1000000000ull);
        next.tv_nsec += (long) (period_ns % 1000000000ull);
        if (next.tv_nsec >= 1000000000L) {
            next.tv_nsec -= 1000000000L;
            next.tv_sec++;
        }

        while (clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &next, NULL) == EINTR) {
        }

        g_maby_isr_ts[MABY_ISR_TYPE_TIMER] = maby_tim_get();
        maby_sem_post(g_maby_isr_sem[MABY_ISR_TYPE_TIMER]);
    }

    return NULL;
}

MABY_ISR_HDL* maby_isr_attach(MABY_ISR_TYPE isr_type, MABY_SEM_HDL* sem, void* args) {
    if (sem == NULL || isr_type >= MABY_ISR_TYPE_COUNT) goto err_1;
    if (g_maby_isr_sem[isr_type] != NULL) goto err_1;

    MABY_ISR_HDL* hdl = (MABY_ISR_HDL*)maby_mem_calloc(sizeof(MABY_ISR_HDL));
    if (hdl == NULL) goto err_1;

    MABY_THREAD_FUNC func;
    int prio = MABY_ISR_PRIO;

    switch (isr_type) {
        case MABY_ISR_TYPE_MCAN0: func = maby_isr_mcan0_task; break;
        case MABY_ISR_TYPE_MCAN1: func = maby_isr_mcan1_task; break;
        case MABY_ISR_TYPE_MCAN2: func = maby_isr_mcan2_task; break;
        case MABY_ISR_TYPE_MCAN3: func = maby_isr_mcan3_task; break;
        case MABY_ISR_TYPE_MCAN4: func = maby_isr_mcan4_task; break;
        case MABY_ISR_TYPE_MCAN5: func = maby_isr_mcan5_task; break;

        case MABY_ISR_TYPE_MCANFD0: func = maby_isr_mcanfd0_task; break;

        case MABY_ISR_TYPE_TIMER:
            if ((uintptr_t)args == 0) goto err_2;
            prio = MABY_ISR_TIMER_PRIO;
            func = maby_isr_timer_task;
            break;

        default: goto err_2;
    }

    if (isr_type != MABY_ISR_TYPE_TIMER && args == NULL) goto err_2;

    hdl->type = isr_type;
    g_maby_isr_sem[isr_type] = sem;
    g_maby_isr_ts[isr_type] = 0;

    hdl->thread = maby_thread_create(MABY_ISR_STACK, prio, func, args);
    if (hdl->thread == NULL) goto err_3;

    return hdl;

err_3:
    g_maby_isr_sem[isr_type] = NULL;
err_2:
    maby_mem_free(hdl);
err_1:
    return NULL;
}

MABY_RET maby_isr_detach(MABY_ISR_HDL* hdl) {
    if (hdl == NULL) return MABY_ERR;

    maby_thread_destroy(hdl->thread);
    g_maby_isr_sem[hdl->type] = NULL;
    maby_mem_free(hdl);

    return MABY_OK;
}

uint64_t maby_isr_get_timestamp(MABY_ISR_HDL* hdl) {
    if (hdl == NULL) return 0;

    return g_maby_isr_ts[hdl->type];
}
