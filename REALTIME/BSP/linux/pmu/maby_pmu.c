#include "maby_pmu.h"
#include "maby_mem.h"
#include "maby_print.h"

#include <errno.h>
#include <linux/perf_event.h>
#include <stdatomic.h>
#include <stdbool.h>
#include <stddef.h>
#include <string.h>
#include <sys/syscall.h>
#include <unistd.h>

typedef struct {
    uint64_t count;
    uint64_t enabled;
    uint64_t running;
    uint64_t value[MABY_PMU_MAX_CHANNELS];
} PMU_SAMPLE;

typedef struct {
    bool supported;
    uint32_t type;
    uint64_t config;
} PMU_EVENT;

typedef struct {
    char name[MABY_PMU_MAX_NAME_LEN];
    int fd;
    _Atomic uint64_t current;
    _Atomic uint64_t min;
    _Atomic uint64_t max;
    _Atomic uint64_t count;
} PMU_CHANNEL;

struct MABY_PMU_HDL {
    atomic_uint count;
    atomic_bool active;
    PMU_SAMPLE start;
    PMU_CHANNEL channels[MABY_PMU_MAX_CHANNELS];
};

#define PMU_HW(id) { true, PERF_TYPE_HARDWARE, (id) }

static const PMU_EVENT pmu_events[MABY_PMU_EVENT_COUNT] = {
    [MABY_PMU_CYCLES] = PMU_HW(PERF_COUNT_HW_CPU_CYCLES),
    [MABY_PMU_INSTRUCTIONS] = PMU_HW(PERF_COUNT_HW_INSTRUCTIONS),
#if defined(__aarch64__)
#define PMU_RAW(id) { true, PERF_TYPE_RAW, (id) }
    [MABY_PMU_ICACHE_ACCESS] = PMU_RAW(0x14),
    [MABY_PMU_ICACHE_MISS] = PMU_RAW(0x01),
    [MABY_PMU_DCACHE_ACCESS] = PMU_RAW(0x04),
    [MABY_PMU_DCACHE_MISS] = PMU_RAW(0x03),
    [MABY_PMU_L2_ACCESS] = PMU_RAW(0x16),
    [MABY_PMU_L2_MISS] = PMU_RAW(0x17),
#else
#define PMU_CACHE(cache, result) \
    { true, PERF_TYPE_HW_CACHE, (cache) | (PERF_COUNT_HW_CACHE_OP_READ << 8) | ((result) << 16) }
    [MABY_PMU_ICACHE_ACCESS] = PMU_CACHE(PERF_COUNT_HW_CACHE_L1I, PERF_COUNT_HW_CACHE_RESULT_ACCESS),
    [MABY_PMU_ICACHE_MISS] = PMU_CACHE(PERF_COUNT_HW_CACHE_L1I, PERF_COUNT_HW_CACHE_RESULT_MISS),
    [MABY_PMU_DCACHE_ACCESS] = PMU_CACHE(PERF_COUNT_HW_CACHE_L1D, PERF_COUNT_HW_CACHE_RESULT_ACCESS),
    [MABY_PMU_DCACHE_MISS] = PMU_CACHE(PERF_COUNT_HW_CACHE_L1D, PERF_COUNT_HW_CACHE_RESULT_MISS),
#endif
};

static int pmu_open(const PMU_EVENT* event, int group_fd, const char* name) {
    struct perf_event_attr attr;
    memset(&attr, 0, sizeof(attr));
    attr.size = sizeof(attr);
    attr.type = event->type;
    attr.config = event->config;
    attr.exclude_hv = 1;
    attr.read_format = PERF_FORMAT_GROUP | PERF_FORMAT_TOTAL_TIME_ENABLED | PERF_FORMAT_TOTAL_TIME_RUNNING;

    int fd = (int)syscall(SYS_perf_event_open, &attr, 0, -1, group_fd, PERF_FLAG_FD_CLOEXEC);

    if (fd < 0 && (errno == EACCES || errno == EPERM)) {
        attr.exclude_kernel = 1;
        fd = (int)syscall(SYS_perf_event_open, &attr, 0, -1, group_fd, PERF_FLAG_FD_CLOEXEC);
        if (fd >= 0) MABY_PRINT(MABY_LOG_INFO, "pmu: %s counts user space only (perf_event_paranoid)", name);
    }

    if (fd < 0) MABY_PRINT(MABY_LOG_ERROR, "pmu: %s: perf_event_open failed: %s", name, strerror(errno));

    return fd;
}

static MABY_RET pmu_read(const MABY_PMU_HDL* hdl, PMU_SAMPLE* sample) {
    ssize_t n;

    do {
        n = read(hdl->channels[0].fd, sample, sizeof(*sample));
    } while (n < 0 && errno == EINTR);

    if (n < (ssize_t)offsetof(PMU_SAMPLE, value)) return MABY_ERR;

    return MABY_OK;
}

static void pmu_update(PMU_CHANNEL* ch, uint64_t value) {
    uint64_t count = atomic_load(&ch->count) + 1u;

    atomic_store(&ch->current, value);
    if (count > MABY_PMU_WARMUP) {
        if (value < atomic_load(&ch->min)) atomic_store(&ch->min, value);
        if (value > atomic_load(&ch->max)) atomic_store(&ch->max, value);
    }
    atomic_store(&ch->count, count);
}

MABY_PMU_HDL* maby_pmu_create(void) {
    return maby_mem_calloc(sizeof(MABY_PMU_HDL));
}

MABY_RET maby_pmu_free(MABY_PMU_HDL* hdl) {
    if (hdl == NULL) return MABY_ERR;

    for (uint32_t i = atomic_load(&hdl->count); i > 0u; i--) {
        close(hdl->channels[i - 1u].fd);
    }

    maby_mem_free(hdl);

    return MABY_OK;
}

int32_t maby_pmu_add(MABY_PMU_HDL* hdl, const char* name, MABY_PMU_EVENT_T event) {
    if (hdl == NULL || name == NULL || (unsigned)event >= MABY_PMU_EVENT_COUNT) return MABY_ERR;

    if (!pmu_events[event].supported) {
        MABY_PRINT(MABY_LOG_ERROR, "pmu: %s: event %d not supported", name, (int)event);
        return MABY_ERR;
    }

    uint32_t count = atomic_load(&hdl->count);
    if (count >= MABY_PMU_MAX_CHANNELS) {
        MABY_PRINT(MABY_LOG_ERROR, "pmu: %s: no free channel", name);
        return MABY_ERR;
    }

    int fd = pmu_open(&pmu_events[event], count > 0u ? hdl->channels[0].fd : -1, name);
    if (fd < 0) return MABY_ERR;

    PMU_CHANNEL* ch = &hdl->channels[count];
    strncpy(ch->name, name, sizeof(ch->name) - 1u);
    ch->fd = fd;
    atomic_store(&ch->min, UINT64_MAX);
    atomic_store(&hdl->count, count + 1u);

    return (int32_t)count;
}

MABY_RET maby_pmu_start(MABY_PMU_HDL* hdl) {
    if (hdl == NULL || atomic_load(&hdl->count) == 0u || atomic_load(&hdl->active)) return MABY_ERR;

    if (pmu_read(hdl, &hdl->start) != MABY_OK) return MABY_ERR;
    atomic_store(&hdl->active, true);

    return MABY_OK;
}

MABY_RET maby_pmu_end(MABY_PMU_HDL* hdl) {
    PMU_SAMPLE now;
    MABY_RET ret = MABY_ERR;

    if (hdl == NULL || !atomic_load(&hdl->active)) return MABY_ERR;

    if (pmu_read(hdl, &now) == MABY_OK && now.count == hdl->start.count &&
        now.enabled - hdl->start.enabled == now.running - hdl->start.running) {
        for (uint64_t i = 0; i < now.count; i++) {
            pmu_update(&hdl->channels[i], now.value[i] - hdl->start.value[i]);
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

    PMU_CHANNEL* ch = &hdl->channels[channel];

    values->count = atomic_load(&ch->count);
    values->current = atomic_load(&ch->current);
    values->min = atomic_load(&ch->min);
    values->max = atomic_load(&ch->max);

    return values->count > MABY_PMU_WARMUP ? MABY_OK : MABY_ERR;
}
