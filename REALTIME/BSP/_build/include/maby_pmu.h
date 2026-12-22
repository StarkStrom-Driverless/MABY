#ifndef _MABY_PMU_H_
#define _MABY_PMU_H_

#include "maby_common_makros.h"

#include <stdint.h>

#define MABY_PMU_MAX_CHANNELS 8u
#define MABY_PMU_MAX_NAME_LEN 32u
#define MABY_PMU_WARMUP 100u

typedef enum {
    MABY_PMU_CYCLES,
    MABY_PMU_INSTRUCTIONS,
    MABY_PMU_ICACHE_ACCESS,
    MABY_PMU_ICACHE_MISS,
    MABY_PMU_DCACHE_ACCESS,
    MABY_PMU_DCACHE_MISS,
    MABY_PMU_L2_ACCESS,
    MABY_PMU_L2_MISS,

    MABY_PMU_EVENT_COUNT
} MABY_PMU_EVENT_T;

typedef struct {
    uint64_t current;
    uint64_t min;
    uint64_t max;
    uint64_t count;
} MABY_PMU_VALUES;

typedef struct MABY_PMU_HDL MABY_PMU_HDL;

MABY_PMU_HDL* maby_pmu_create(void);
MABY_RET maby_pmu_free(MABY_PMU_HDL* hdl);

int32_t maby_pmu_add(MABY_PMU_HDL* hdl, const char* name, MABY_PMU_EVENT_T event);

MABY_RET maby_pmu_start(MABY_PMU_HDL* hdl);
MABY_RET maby_pmu_end(MABY_PMU_HDL* hdl);

const char* maby_pmu_name(MABY_PMU_HDL* hdl, uint32_t channel);
MABY_RET maby_pmu_get(MABY_PMU_HDL* hdl, uint32_t channel, MABY_PMU_VALUES* values);

#endif
