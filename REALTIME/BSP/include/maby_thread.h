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



struct MABY_THREAD_HDL;
typedef void* (*MABY_THREAD_FUNC)(struct MABY_THREAD_HDL* self, void* arg);

typedef struct MABY_THREAD_HDL {
    pthread_t thread;
    MABY_THREAD_FUNC func;
    void* arg;
    MABY_SEM_HDL* stop_sem;
}MABY_THREAD_HDL;

MABY_THREAD_HDL* maby_thread_create(int stack_size, int prio, MABY_THREAD_FUNC func, void* arg);
bool maby_thread_alive(MABY_THREAD_HDL* hdl);
#define MABY_THREAD_STOP_TIMEOUT_MS 1000u
MABY_RET maby_thread_destroy(MABY_THREAD_HDL* hdl);

#endif