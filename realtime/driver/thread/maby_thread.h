#ifndef _MABY_THREAD_H_
#define _MABY_THREAD_H_

#include "maby_mem.h"
#include "maby_common.h"

#include <stdbool.h>
#include <stddef.h>
#include <pthread.h>
#include <time.h>
#include <stdint.h>
#include "maby_sem.h"



typedef struct {
    pthread_t thread;
    bool created;
    bool started;
    struct timespec next;
    bool period_started;
    void *(*func)(void *);
    void* arg;
    MABY_SEM_HDL* start_sem;
    MABY_SEM_HDL* stop_sem;
    MABY_SEM_HDL* done_sem;
}MABY_THREAD_HDL;

MABY_THREAD_HDL* maby_thread_hdl_create(void);
MABY_RET maby_thread_create(MABY_THREAD_HDL* hdl, int stack_size, int prio, void *(*func)(void *), void* arg);
MABY_RET maby_thread_start(MABY_THREAD_HDL* hdl);
MABY_RET maby_thread_wait_period(MABY_THREAD_HDL* hdl, uint64_t period_ns);
bool maby_thread_alive(MABY_THREAD_HDL* hdl);
#define MABY_THREAD_STOP_TIMEOUT_MS 1000u
MABY_RET maby_thread_destroy(MABY_THREAD_HDL* hdl);

#endif