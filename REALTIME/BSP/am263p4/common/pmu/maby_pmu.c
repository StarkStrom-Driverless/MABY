#include "maby_pmu.h"
#include "maby_mem.h"
#include "maby_print.h"

#include <kernel/dpl/HwiP.h>

#include <stdatomic.h>
#include <stdbool.h>
#include <stddef.h>
#include <string.h>

#define PMU_COUNTERS 3u
#define PMU_CYCLE_COUNTER 31u
#define PMU_NO_EVENT 0xFFFFu
#define PMU_CYCLE_EVENT 0xFFu

#define PMU_PMCR_E (1u << 0)
#define PMU_PMCR_D (1u << 3)
#define PMU_PMCR_N(pmcr) (((pmcr) >> 11) & 0x1Fu)

#define PMU_CP15_READ(crm, op2, val) __asm volatile("mrc p15, 0, %0, c9, " #crm ", " #op2 : "=r"(val))
#define PMU_CP15_WRITE(crm, op2, val) __asm volatile("mcr p15, 0, %0, c9, " #crm ", " #op2 : : "r"(val))

typedef struct {
    char name[MABY_PMU_MAX_NAME_LEN];
    uint32_t counter;
    uint32_t start;
    MABY_PMU_VALUES values;
} PMU_CHANNEL;

struct MABY_PMU_HDL {
    atomic_uint count;
    atomic_bool active;
    uint32_t start_count;
    uint32_t counters;
    PMU_CHANNEL channels[MABY_PMU_MAX_CHANNELS];
};

static const uint16_t pmu_events[MABY_PMU_EVENT_COUNT] = {
    [MABY_PMU_CYCLES] = PMU_CYCLE_EVENT,
    [MABY_PMU_INSTRUCTIONS] = 0x08u,
    [MABY_PMU_ICACHE_ACCESS] = 0x58u,
    [MABY_PMU_ICACHE_MISS] = 0x01u,
    [MABY_PMU_DCACHE_ACCESS] = 0x04u,
    [MABY_PMU_DCACHE_MISS] = 0x03u,
    [MABY_PMU_L2_ACCESS] = PMU_NO_EVENT,
    [MABY_PMU_L2_MISS] = PMU_NO_EVENT,
};

static MABY_PMU_HDL* g_pmu = NULL;

static inline void pmu_isb(void) {
    __asm volatile("isb" : : : "memory");
}

static inline uint32_t pmu_counter_read(uint32_t counter) {
    uint32_t val;

    if (counter == PMU_CYCLE_COUNTER) {
        PMU_CP15_READ(c13, 0, val);
        return val;
    }

    PMU_CP15_WRITE(c12, 5, counter);
    pmu_isb();
    PMU_CP15_READ(c13, 2, val);

    return val;
}

static void pmu_counter_setup(uint32_t counter, uint32_t event) {
    uint32_t mask = 1u << counter;
    uint32_t zero = 0u;

    uintptr_t key = HwiP_disable();
    PMU_CP15_WRITE(c12, 2, mask);
    PMU_CP15_WRITE(c14, 2, mask);
    PMU_CP15_WRITE(c12, 5, counter);
    pmu_isb();
    PMU_CP15_WRITE(c13, 1, event);
    PMU_CP15_WRITE(c13, 2, zero);
    PMU_CP15_WRITE(c12, 3, mask);
    PMU_CP15_WRITE(c12, 1, mask);
    pmu_isb();
    HwiP_restore(key);
}

static void pmu_counter_disable(uint32_t counter) {
    uint32_t mask = 1u << counter;

    PMU_CP15_WRITE(c12, 2, mask);
    pmu_isb();
}

static void pmu_update(MABY_PMU_VALUES* values, uint32_t value) {
    values->current = value;
    values->count++;

    if (values->count > MABY_PMU_WARMUP) {
        if (value < values->min) values->min = value;
        if (value > values->max) values->max = value;
    }
}

MABY_PMU_HDL* maby_pmu_create(void) {
    uint32_t pmcr;
    uint32_t cycle_mask = 1u << PMU_CYCLE_COUNTER;

    if (g_pmu != NULL) {
        MABY_PRINT(MABY_LOG_ERROR, "pmu: already in use on this core");
        return NULL;
    }

    PMU_CP15_READ(c12, 0, pmcr);
    if (PMU_PMCR_N(pmcr) < PMU_COUNTERS) {
        MABY_PRINT(MABY_LOG_ERROR, "pmu: only %u event counters", (unsigned)PMU_PMCR_N(pmcr));
        return NULL;
    }

    MABY_PMU_HDL* hdl = maby_mem_calloc(sizeof(MABY_PMU_HDL));
    if (hdl == NULL) return NULL;

    pmcr = (pmcr | PMU_PMCR_E) & ~PMU_PMCR_D;
    PMU_CP15_WRITE(c12, 0, pmcr);
    PMU_CP15_WRITE(c12, 1, cycle_mask);
    pmu_isb();

    g_pmu = hdl;

    return hdl;
}

MABY_RET maby_pmu_free(MABY_PMU_HDL* hdl) {
    if (hdl == NULL) return MABY_ERR;

    for (uint32_t i = 0; i < hdl->counters; i++) {
        pmu_counter_disable(i);
    }

    g_pmu = NULL;
    maby_mem_free(hdl);

    return MABY_OK;
}

int32_t maby_pmu_add(MABY_PMU_HDL* hdl, const char* name, MABY_PMU_EVENT_T event) {
    if (hdl == NULL || name == NULL || (unsigned)event >= MABY_PMU_EVENT_COUNT) return MABY_ERR;

    if (pmu_events[event] == PMU_NO_EVENT) {
        MABY_PRINT(MABY_LOG_ERROR, "pmu: %s: event %d not supported", name, (int)event);
        return MABY_ERR;
    }

    uint32_t count = atomic_load(&hdl->count);
    if (count >= MABY_PMU_MAX_CHANNELS) {
        MABY_PRINT(MABY_LOG_ERROR, "pmu: %s: no free channel", name);
        return MABY_ERR;
    }

    PMU_CHANNEL* ch = &hdl->channels[count];

    if (pmu_events[event] == PMU_CYCLE_EVENT) {
        ch->counter = PMU_CYCLE_COUNTER;
    } else if (hdl->counters < PMU_COUNTERS) {
        ch->counter = hdl->counters++;
        pmu_counter_setup(ch->counter, pmu_events[event]);
    } else {
        MABY_PRINT(MABY_LOG_ERROR, "pmu: %s: all %u event counters in use", name, (unsigned)PMU_COUNTERS);
        return MABY_ERR;
    }

    strncpy(ch->name, name, sizeof(ch->name) - 1u);
    ch->values.min = UINT64_MAX;
    atomic_store(&hdl->count, count + 1u);

    return (int32_t)count;
}

MABY_RET maby_pmu_start(MABY_PMU_HDL* hdl) {
    if (hdl == NULL || atomic_load(&hdl->active)) return MABY_ERR;

    uint32_t count = atomic_load(&hdl->count);
    if (count == 0u) return MABY_ERR;

    uintptr_t key = HwiP_disable();
    pmu_isb();
    for (uint32_t i = 0; i < count; i++) {
        hdl->channels[i].start = pmu_counter_read(hdl->channels[i].counter);
    }
    HwiP_restore(key);

    hdl->start_count = count;
    atomic_store(&hdl->active, true);

    return MABY_OK;
}

MABY_RET maby_pmu_end(MABY_PMU_HDL* hdl) {
    uint32_t now[MABY_PMU_MAX_CHANNELS];
    MABY_RET ret = MABY_ERR;

    if (hdl == NULL || !atomic_load(&hdl->active)) return MABY_ERR;

    uint32_t count = atomic_load(&hdl->count);

    uintptr_t key = HwiP_disable();
    pmu_isb();
    for (uint32_t i = 0; i < count; i++) {
        now[i] = pmu_counter_read(hdl->channels[i].counter);
    }
    HwiP_restore(key);

    if (count == hdl->start_count) {
        for (uint32_t i = 0; i < count; i++) {
            pmu_update(&hdl->channels[i].values, now[i] - hdl->channels[i].start);
        }
        ret = MABY_OK;
    }

    atomic_store(&hdl->active, false);

    return ret;
}

const char* maby_pmu_name(MABY_PMU_HDL* hdl, uint32_t channel) {
    if (hdl == NULL || channel >= atomic_load(&hdl->count)) return NULL;

    return hdl->channels[channel].name;
}

MABY_RET maby_pmu_get(MABY_PMU_HDL* hdl, uint32_t channel, MABY_PMU_VALUES* values) {
    if (hdl == NULL || values == NULL || channel >= atomic_load(&hdl->count)) return MABY_ERR;

    uintptr_t key = HwiP_disable();
    *values = hdl->channels[channel].values;
    HwiP_restore(key);

    return values->count > MABY_PMU_WARMUP ? MABY_OK : MABY_ERR;
}
