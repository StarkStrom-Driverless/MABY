#include "maby_isr_priv.h"
#include "maby_tim.h"

#include <errno.h>
#include <stdint.h>
#include <time.h>

void* maby_isr_timer_task(MABY_THREAD_HDL* self, void* args) {
    MABY_ISR_HDL* hdl = args;
    uint64_t period_ns = (uint64_t)(uintptr_t)hdl->args * 1000u;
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

        maby_pmu_start(hdl->pmu);

        if (hdl->perf != NULL) {
            maby_perf_mon_update(hdl->perf, hdl->stat, maby_tim_get());
        }
        maby_sem_post(hdl->sem);
    }

    return NULL;
}
