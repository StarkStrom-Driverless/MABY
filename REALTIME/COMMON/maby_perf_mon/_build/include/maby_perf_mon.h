#ifndef _MABY_PERF_MON_H_
#define _MABY_PERF_MON_H_

#include "maby_common.h"
#include "maby_mtx.h"
#include "maby_sem.h"
#include "maby_thread.h"

#include <stdint.h>

#define MABY_PERF_MON_HISTOGRAM_RESOLUTION 10u
#define MABY_PERF_MON_HISTOGRAM_DEPTH 30u
#define MABY_PERF_MON_PRINT_MS 1000u
#define MABY_PERF_MON_STACK 16384

typedef enum {
    MABY_PERF_MON_MODEL,
    MABY_PERF_MON_CAN,
    MABY_PERF_MON_ETH,
}MABY_PERF_MON_SOURCE_T;

typedef enum {

    MABY_PERF_MON_C0ITTJ,
    MABY_PERF_MON_C1ITTJ,
    MABY_PERF_MON_C2ITTJ,
    MABY_PERF_MON_C3ITTJ,
    MABY_PERF_MON_C4ITTJ,
    MABY_PERF_MON_C5ITTJ,

    MABY_PERF_MON_C0DET,
    MABY_PERF_MON_C1DET,
    MABY_PERF_MON_C2DET,
    MABY_PERF_MON_C3DET,
    MABY_PERF_MON_C4DET,
    MABY_PERF_MON_C5DET,

    MABY_PERF_MON_CTIPC,
    MABY_PERF_MON_CxEET,

    MABY_PERF_MON_MCI,
    MABY_PERF_MON_MTJ,
    MABY_PERF_MON_MET,
    MABY_PERF_MON_MXET,

    MABY_PERF_MON_COUNT
}MABY_PERF_MON_STATICS_T;

typedef struct {
    uint64_t count;
    uint64_t min;
    uint64_t max;
    uint64_t last;
    uint64_t histogram[MABY_PERF_MON_HISTOGRAM_DEPTH];
}MABY_PERF_STATIC;

typedef struct {
    MABY_PERF_STATIC stat[MABY_PERF_MON_COUNT];
}MABY_PERF_MON;

typedef struct {
    MABY_MTX_HDL* mtx;
    MABY_PERF_MON* mon;
    MABY_PERF_MON_SOURCE_T src;
    MABY_THREAD_HDL* thread;
    MABY_SEM_HDL* sem;
    volatile bool running;
}MABY_PERF_MON_HDL;

MABY_PERF_MON_HDL* maby_perf_mon_create(void* shm, MABY_PERF_MON_SOURCE_T src);
MABY_RET maby_perf_mon_free(MABY_PERF_MON_HDL* hdl);

MABY_RET maby_perf_mon_update(MABY_PERF_MON_HDL* hdl, MABY_PERF_MON_STATICS_T stat, uint64_t val);

#endif
