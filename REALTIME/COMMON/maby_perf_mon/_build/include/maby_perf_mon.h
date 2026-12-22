#ifndef _MABY_PERF_MON_H_
#define _MABY_PERF_MON_H_

#include "maby_common.h"
#include "maby_mtx.h"
#include "maby_sem.h"
#include "maby_thread.h"
#include "maby_cli.h"
#include "maby_can_ll.h"
#include "maby_pmu.h"
#include "tgtcfg.h"

#include <stddef.h>
#include <stdint.h>
#include <stdatomic.h>

#define MABY_PERF_MON_HISTOGRAM (MABY_TGTCFG_PERF_MON && MABY_TGTCFG_PERF_MON_HISTOGRAM)
#define MABY_PERF_MON_HISTOGRAM_DEPTH 400u
#define MABY_PERF_MON_PRINT_MS 1000u
#define MABY_PERF_MON_STACK 16384
#define MABY_PERF_MON_FLUSH_DIV 50u
#define MABY_PERF_MON_WARMUP 100u
#define MABY_PERF_MON_CAN_CHANNELS 8u

typedef enum {
    MABY_PERF_MON_MODEL,
    MABY_PERF_MON_CAN,
    MABY_PERF_MON_ETH,
}MABY_PERF_MON_SOURCE_T;

typedef enum {
    MABY_PERF_MON_C0IET,
    MABY_PERF_MON_C1IET,
    MABY_PERF_MON_C2IET,
    MABY_PERF_MON_C3IET,
    MABY_PERF_MON_C4IET,
    MABY_PERF_MON_C5IET,
    MABY_PERF_MON_C6IET,
    MABY_PERF_MON_C7IET,

    MABY_PERF_MON_C0ITTJ,
    MABY_PERF_MON_C1ITTJ,
    MABY_PERF_MON_C2ITTJ,
    MABY_PERF_MON_C3ITTJ,
    MABY_PERF_MON_C4ITTJ,
    MABY_PERF_MON_C5ITTJ,
    MABY_PERF_MON_C6ITTJ,
    MABY_PERF_MON_C7ITTJ,

    MABY_PERF_MON_C0DET,
    MABY_PERF_MON_C1DET,
    MABY_PERF_MON_C2DET,
    MABY_PERF_MON_C3DET,
    MABY_PERF_MON_C4DET,
    MABY_PERF_MON_C5DET,
    MABY_PERF_MON_C6DET,
    MABY_PERF_MON_C7DET,

    MABY_PERF_MON_CTIPC,
    MABY_PERF_MON_CxEST,
    MABY_PERF_MON_CxEET,

    MABY_PERF_MON_MIET,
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
    _Atomic uint64_t ts;
#if MABY_PERF_MON_HISTOGRAM
    uint32_t histogram_ref;
    uint32_t histogram_unit;
    uint32_t histogram[MABY_PERF_MON_HISTOGRAM_DEPTH];
#endif
}MABY_PERF_STATIC;

typedef struct {
#if MABY_TGTCFG_PERF_MON
    MABY_PERF_STATIC stat[MABY_PERF_MON_COUNT];
#endif
    uint32_t can_available;
    uint32_t can_status_valid;
    MABY_CAN_LL_STATUS can_status[MABY_PERF_MON_CAN_CHANNELS];
}MABY_PERF_MON;

typedef struct {
    MABY_MTX_HDL* mtx;
    MABY_PERF_MON* mon;
    MABY_PERF_MON* local;
    MABY_PERF_MON_SOURCE_T src;
    int first;
    int last;
    uint32_t flush_cnt;
    MABY_THREAD_HDL* thread;
    MABY_SEM_HDL* quit;
    struct OTL_TUI_HDL* tui;
    const MABY_CLI_HDL* cli;
    MABY_PMU_HDL* pmu;
    MABY_PERF_STATIC* pmu_stat;
    uint32_t pmu_count;
}MABY_PERF_MON_HDL;

#if MABY_TGTCFG_PERF_MON

MABY_PERF_MON_HDL* maby_perf_mon_create(void* shm, MABY_PERF_MON_SOURCE_T src, const MABY_CLI_HDL* cli, MABY_SEM_HDL* quit, MABY_PMU_HDL* pmu);
MABY_RET maby_perf_mon_free(MABY_PERF_MON_HDL* hdl);
MABY_RET maby_perf_mon_update(MABY_PERF_MON_HDL* hdl, MABY_PERF_MON_STATICS_T stat, uint64_t ts);
MABY_RET maby_perf_mon_can_status(MABY_PERF_MON_HDL* hdl, uint8_t channel, const MABY_CAN_LL_STATUS* status);

#else

static inline MABY_PERF_MON_HDL* maby_perf_mon_create(void* shm, MABY_PERF_MON_SOURCE_T src, const MABY_CLI_HDL* cli, MABY_SEM_HDL* quit, MABY_PMU_HDL* pmu) { return NULL; }
static inline MABY_RET maby_perf_mon_free(MABY_PERF_MON_HDL* hdl) { return MABY_OK; }
static inline MABY_RET maby_perf_mon_update(MABY_PERF_MON_HDL* hdl, MABY_PERF_MON_STATICS_T stat, uint64_t ts) { return MABY_OK; }
static inline MABY_RET maby_perf_mon_can_status(MABY_PERF_MON_HDL* hdl, uint8_t channel, const MABY_CAN_LL_STATUS* status) { return MABY_OK; }

#endif

#if MABY_PERF_MON_HISTOGRAM

MABY_RET maby_perf_mon_histo_config(MABY_PERF_MON_HDL* hdl, MABY_PERF_MON_STATICS_T stat, uint64_t center);
MABY_RET maby_perf_mon_pmu_init(MABY_PERF_MON_HDL* hdl);
MABY_RET maby_perf_mon_pmu_update(MABY_PERF_MON_HDL* hdl);
void maby_perf_mon_histo_print(MABY_PERF_MON_HDL* hdl);

#else

static inline MABY_RET maby_perf_mon_histo_config(MABY_PERF_MON_HDL* hdl, MABY_PERF_MON_STATICS_T stat, uint64_t center) { return MABY_OK; }
static inline MABY_RET maby_perf_mon_pmu_init(MABY_PERF_MON_HDL* hdl) { return MABY_OK; }
static inline MABY_RET maby_perf_mon_pmu_update(MABY_PERF_MON_HDL* hdl) { return MABY_OK; }
static inline void maby_perf_mon_histo_print(MABY_PERF_MON_HDL* hdl) {}

#endif

#endif
