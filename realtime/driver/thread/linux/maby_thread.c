#define _POSIX_C_SOURCE 200809L

#include "maby_thread.h"
#include "maby_mem.h"

#include <errno.h>
#include <limits.h>
#include <sched.h>

static void* thread_entry(void* p) {
    MABY_THREAD_HDL* hdl = p;

    void* ret = NULL;

    if (maby_sem_wait(hdl->start_sem) == MABY_OK) {
        ret = hdl->func(hdl->arg);
    }

    maby_sem_post(hdl->done_sem);

    return ret;
}

MABY_THREAD_HDL* maby_thread_hdl_create(void) {
    MABY_THREAD_HDL* hdl = maby_mem_calloc(sizeof(MABY_THREAD_HDL));
    if (hdl == NULL) {
        return NULL;
    }

    hdl->start_sem = maby_sem_create(0);
    hdl->stop_sem  = maby_sem_create(0);
    hdl->done_sem  = maby_sem_create(0);
    if (hdl->start_sem == NULL || hdl->stop_sem == NULL || hdl->done_sem == NULL) {
        maby_sem_free(hdl->start_sem);
        maby_sem_free(hdl->stop_sem);
        maby_sem_free(hdl->done_sem);
        maby_mem_free(hdl);
        return NULL;
    }

    return hdl;
}

MABY_RET maby_thread_create(MABY_THREAD_HDL* hdl, int stack_size, int prio, void *(*func)(void *), void* arg) {
    if (hdl == NULL || func == NULL || hdl->created) {
        return MABY_ERR;
    }

    pthread_attr_t attr;
    if (pthread_attr_init(&attr) != 0) {
        return MABY_ERR;
    }

    MABY_RET ret = MABY_ERR;
    bool realtime = false;

    if (stack_size > 0) {
        size_t size = (size_t) stack_size;
        if (size < PTHREAD_STACK_MIN) {
            size = PTHREAD_STACK_MIN;
        }
        if (pthread_attr_setstacksize(&attr, size) != 0) {
            goto out;
        }
    }


    if (prio > 0) {
        int min = sched_get_priority_min(SCHED_FIFO);
        int max = sched_get_priority_max(SCHED_FIFO);
        struct sched_param param = { .sched_priority = prio < min ? min : (prio > max ? max : prio) };

        if (pthread_attr_setinheritsched(&attr, PTHREAD_EXPLICIT_SCHED) != 0 ||
            pthread_attr_setschedpolicy(&attr, SCHED_FIFO) != 0 ||
            pthread_attr_setschedparam(&attr, &param) != 0) {
            goto out;
        }
        realtime = true;
    }

    hdl->func = func;
    hdl->arg  = arg;

    int err = pthread_create(&hdl->thread, &attr, thread_entry, hdl);
    if (err == EPERM && realtime) {

        pthread_attr_setinheritsched(&attr, PTHREAD_INHERIT_SCHED);
        err = pthread_create(&hdl->thread, &attr, thread_entry, hdl);
    }
    if (err != 0) {
        goto out;
    }

    hdl->created = true;
    ret = MABY_OK;

out:
    pthread_attr_destroy(&attr);
    return ret;
}

MABY_RET maby_thread_start(MABY_THREAD_HDL* hdl) {
    if (hdl == NULL || !hdl->created) {
        return MABY_ERR;
    }

    hdl->started = true;

    return maby_sem_post(hdl->start_sem);
}

MABY_RET maby_thread_wait_period(MABY_THREAD_HDL* hdl, uint64_t period_ns) {
    if (hdl == NULL) {
        return MABY_ERR;
    }

    if (!hdl->period_started) {
        if (clock_gettime(CLOCK_MONOTONIC, &hdl->next) != 0) {
            return MABY_ERR;
        }
        hdl->period_started = true;
    }

    hdl->next.tv_sec  += (time_t) (period_ns / 1000000000ull);
    hdl->next.tv_nsec += (long) (period_ns % 1000000000ull);
    if (hdl->next.tv_nsec >= 1000000000L) {
        hdl->next.tv_nsec -= 1000000000L;
        hdl->next.tv_sec++;
    }

    while (clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &hdl->next, NULL) == EINTR) {
    }

    return MABY_OK;
}

bool maby_thread_alive(MABY_THREAD_HDL* hdl) {
    if (hdl == NULL) {
        return false;
    }

    if (maby_sem_try_wait(hdl->stop_sem) == MABY_OK) {
        maby_sem_post(hdl->stop_sem);
        return false;
    }

    return true;
}

MABY_RET maby_thread_destroy(MABY_THREAD_HDL* hdl) {
    if (hdl == NULL) {
        return MABY_ERR;
    }

    MABY_RET ret = MABY_OK;

    if (hdl->created) {
        maby_sem_post(hdl->stop_sem);
        if (!hdl->started) {

            maby_sem_post(hdl->start_sem);
        }

        if (maby_sem_timed_wait(hdl->done_sem, MABY_THREAD_STOP_TIMEOUT_MS) != MABY_OK) {
            pthread_cancel(hdl->thread);
            return MABY_TIMEOUT;
        }

        if (pthread_join(hdl->thread, NULL) != 0) {
            ret = MABY_ERR;
        }
    }

    maby_sem_free(hdl->start_sem);
    maby_sem_free(hdl->stop_sem);
    maby_sem_free(hdl->done_sem);
    maby_mem_free(hdl);

    return ret;
}
