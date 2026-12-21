#define _GNU_SOURCE

#include "maby_thread.h"
#include "maby_mem.h"
#include "maby_print.h"

#include <errno.h>
#include <limits.h>
#include <pthread.h>
#include <sched.h>

struct MABY_THREAD_HDL {
    pthread_t thread;
    MABY_THREAD_FUNC func;
    void* arg;
    MABY_SEM_HDL* stop_sem;
    MABY_SEM_HDL* done_sem;
};

static void* thread_entry(void* p) {
    MABY_THREAD_HDL* hdl = p;
    void* ret = hdl->func(hdl, hdl->arg);
    maby_sem_post(hdl->done_sem);
    return ret;
}

MABY_THREAD_HDL* maby_thread_create(int stack_size, int prio, MABY_THREAD_FUNC func, void* arg) {
    if (func == NULL) {
        return NULL;
    }

    MABY_THREAD_HDL* hdl = maby_mem_calloc(sizeof(MABY_THREAD_HDL));
    if (hdl == NULL) {
        return NULL;
    }

    hdl->stop_sem = maby_sem_create(0);
    if (hdl->stop_sem == NULL) {
        maby_mem_free(hdl);
        return NULL;
    }

    hdl->done_sem = maby_sem_create(0);
    if (hdl->done_sem == NULL) {
        maby_sem_free(hdl->stop_sem);
        maby_mem_free(hdl);
        return NULL;
    }

    hdl->func = func;
    hdl->arg  = arg;

    pthread_attr_t attr;
    if (pthread_attr_init(&attr) != 0) {
        maby_sem_free(hdl->done_sem);
        maby_sem_free(hdl->stop_sem);
        maby_mem_free(hdl);
        return NULL;
    }

    bool ok = false;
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


    int err = pthread_create(&hdl->thread, &attr, thread_entry, hdl);
    if (err == EPERM && realtime) {

        pthread_attr_setinheritsched(&attr, PTHREAD_INHERIT_SCHED);
        err = pthread_create(&hdl->thread, &attr, thread_entry, hdl);
    }
    if (err != 0) {
        goto out;
    }

    ok = true;

out:
    pthread_attr_destroy(&attr);
    if (!ok) {
        maby_sem_free(hdl->done_sem);
        maby_sem_free(hdl->stop_sem);
        maby_mem_free(hdl);
        return NULL;
    }
    return hdl;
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

bool maby_thread_sleep(MABY_THREAD_HDL* hdl, uint32_t timeout_ms) {
    if (hdl == NULL) {
        return false;
    }

    if (maby_sem_timed_wait(hdl->stop_sem, timeout_ms) == MABY_OK) {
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

    maby_sem_post(hdl->stop_sem);

    if (maby_sem_timed_wait(hdl->done_sem, MABY_THREAD_STOP_TIMEOUT_MS) != MABY_OK) {
        MABY_PRINT(MABY_LOG_WARN, "thread did not stop within %u ms, cancelling", (unsigned)MABY_THREAD_STOP_TIMEOUT_MS);
        pthread_cancel(hdl->thread);
        ret = MABY_TIMEOUT;
    }

    if (pthread_join(hdl->thread, NULL) != 0 && ret == MABY_OK) {
        ret = MABY_ERR;
    }

    maby_sem_free(hdl->done_sem);
    maby_sem_free(hdl->stop_sem);
    maby_mem_free(hdl);

    return ret;
}
