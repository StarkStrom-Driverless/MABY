#include "maby_perf_mon.h"

#if MABY_PERF_MON_HISTOGRAM

#include "maby_perf_mon_priv.h"
#include "maby_uart.h"
#include "maby_tim.h"

#include <inttypes.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#define HISTO_LINE_LEN 1024u
#define HISTO_ENTRY_LEN 48u

#define HISTO_SEGMENTS 6u
#define HISTO_MID 10u
#define HISTO_COARSE 100u
#define HISTO_FINE_SPAN 100u
#define HISTO_MID_SPAN 500u
#define HISTO_END 10000u

#define HISTO_LOG_BITS 6u
#define HISTO_LOG_STEPS (1u << HISTO_LOG_BITS)

typedef struct {
    uint32_t start;
    uint32_t width;
} HISTO_SEGMENT;

static const char* const histo_name[MABY_PERF_MON_COUNT] = {
    [MABY_PERF_MON_C0IET]  = "C0IET",
    [MABY_PERF_MON_C1IET]  = "C1IET",
    [MABY_PERF_MON_C2IET]  = "C2IET",
    [MABY_PERF_MON_C3IET]  = "C3IET",
    [MABY_PERF_MON_C4IET]  = "C4IET",
    [MABY_PERF_MON_C5IET]  = "C5IET",
    [MABY_PERF_MON_C6IET]  = "C6IET",
    [MABY_PERF_MON_C7IET]  = "C7IET",
    [MABY_PERF_MON_C0ITTJ] = "C0ITTJ",
    [MABY_PERF_MON_C1ITTJ] = "C1ITTJ",
    [MABY_PERF_MON_C2ITTJ] = "C2ITTJ",
    [MABY_PERF_MON_C3ITTJ] = "C3ITTJ",
    [MABY_PERF_MON_C4ITTJ] = "C4ITTJ",
    [MABY_PERF_MON_C5ITTJ] = "C5ITTJ",
    [MABY_PERF_MON_C6ITTJ] = "C6ITTJ",
    [MABY_PERF_MON_C7ITTJ] = "C7ITTJ",
    [MABY_PERF_MON_C0DET]  = "C0DET",
    [MABY_PERF_MON_C1DET]  = "C1DET",
    [MABY_PERF_MON_C2DET]  = "C2DET",
    [MABY_PERF_MON_C3DET]  = "C3DET",
    [MABY_PERF_MON_C4DET]  = "C4DET",
    [MABY_PERF_MON_C5DET]  = "C5DET",
    [MABY_PERF_MON_C6DET]  = "C6DET",
    [MABY_PERF_MON_C7DET]  = "C7DET",
    [MABY_PERF_MON_CTIPC]  = "CTIPC",
    [MABY_PERF_MON_CxEST]  = "CEST",
    [MABY_PERF_MON_CxEET]  = "CEET",
    [MABY_PERF_MON_MIET]   = "MIET",
    [MABY_PERF_MON_MCI]    = "MCI",
    [MABY_PERF_MON_MTJ]    = "MTJ",
    [MABY_PERF_MON_MET]    = "MET",
    [MABY_PERF_MON_MXET]   = "XET"
};

static uint32_t histo_below(uint32_t center, uint32_t span) {
    return center > span ? center - span : 0u;
}

static void histo_segments(const MABY_PERF_STATIC* s, HISTO_SEGMENT* seg) {
    const uint32_t unit = s->histogram_unit;
    const uint32_t center = s->histogram_ref;
    const uint32_t outer = center + HISTO_MID_SPAN * unit;
    const uint32_t end = HISTO_END * unit;

    seg[0] = (HISTO_SEGMENT){0u, HISTO_COARSE * unit};
    seg[1] = (HISTO_SEGMENT){histo_below(center, HISTO_MID_SPAN * unit), HISTO_MID * unit};
    seg[2] = (HISTO_SEGMENT){histo_below(center, HISTO_FINE_SPAN * unit), unit};
    seg[3] = (HISTO_SEGMENT){center + HISTO_FINE_SPAN * unit, HISTO_MID * unit};
    seg[4] = (HISTO_SEGMENT){outer, HISTO_COARSE * unit};
    seg[5] = (HISTO_SEGMENT){end > outer ? end : outer, HISTO_COARSE * unit};
}

static uint32_t histo_segment_count(const HISTO_SEGMENT* seg) {
    return (seg[1].start - seg[0].start + seg[0].width - 1u) / seg[0].width;
}

static uint32_t histo_time_bucket(const MABY_PERF_STATIC* s, uint64_t val) {
    const uint32_t v = val > UINT32_MAX ? UINT32_MAX : (uint32_t)val;
    HISTO_SEGMENT seg[HISTO_SEGMENTS];
    uint32_t bucket = 0;

    histo_segments(s, seg);

    for (uint32_t i = 0; i < HISTO_SEGMENTS - 1u; i++) {
        if (v < seg[i + 1u].start) return bucket + (v - seg[i].start) / seg[i].width;

        bucket += histo_segment_count(&seg[i]);
    }

    return bucket;
}

static bool histo_time_range(const MABY_PERF_STATIC* s, uint32_t bucket, uint64_t* lo, uint64_t* hi) {
    HISTO_SEGMENT seg[HISTO_SEGMENTS];

    histo_segments(s, seg);

    for (uint32_t i = 0; i < HISTO_SEGMENTS - 1u; i++) {
        const uint32_t count = histo_segment_count(&seg[i]);

        if (bucket < count) {
            *lo = seg[i].start + bucket * seg[i].width;
            *hi = *lo + seg[i].width;
            if (*hi > seg[i + 1u].start) *hi = seg[i + 1u].start;
            return true;
        }

        bucket -= count;
    }

    *lo = seg[HISTO_SEGMENTS - 1u].start;
    *hi = *lo + seg[HISTO_SEGMENTS - 1u].width;

    return bucket == 0u;
}

static uint32_t histo_log_slot(uint64_t val) {
    uint32_t shift = 0;

    if (val >= HISTO_LOG_STEPS) shift = 63u - (uint32_t)__builtin_clzll(val) - HISTO_LOG_BITS;

    return shift * HISTO_LOG_STEPS + (uint32_t)(val >> shift);
}

static uint64_t histo_log_start(uint32_t slot) {
    if (slot < 2u * HISTO_LOG_STEPS) return slot;

    return (uint64_t)(HISTO_LOG_STEPS + slot % HISTO_LOG_STEPS) << (slot / HISTO_LOG_STEPS - 1u);
}

static bool histo_range(const MABY_PERF_STATIC* s, uint32_t bucket, uint64_t* lo, uint64_t* hi) {
    if (bucket >= MABY_PERF_MON_HISTOGRAM_DEPTH) return false;
    if (s->histogram_unit != 0u) return histo_time_range(s, bucket, lo, hi);

    *lo = histo_log_start(s->histogram_ref + bucket);
    *hi = histo_log_start(s->histogram_ref + bucket + 1u);

    return true;
}

static void histo_count(MABY_PERF_STATIC* s, uint32_t bucket) {
    if (bucket >= MABY_PERF_MON_HISTOGRAM_DEPTH) bucket = MABY_PERF_MON_HISTOGRAM_DEPTH - 1u;

    s->histogram[bucket]++;
}

void maby_perf_mon_histo_reset(MABY_PERF_STATIC* s) {
    const uint32_t res = maby_tim_resolution_ns();

    memset(s->histogram, 0, sizeof(s->histogram));

    s->histogram_unit = res < 1000u ? 1000u / res : 1u;
    s->histogram_ref = HISTO_FINE_SPAN * s->histogram_unit;
}

void maby_perf_mon_histo_update(MABY_PERF_STATIC* s, uint64_t val) {
    histo_count(s, histo_time_bucket(s, val));
}

void maby_perf_mon_histo_pmu_update(MABY_PERF_STATIC* s, uint64_t val) {
    if (val < s->min) s->min = val;
    if (val > s->max) s->max = val;

    if (++s->count > MABY_PERF_MON_WARMUP) {
        const uint32_t slot = histo_log_slot(val);

        histo_count(s, slot > s->histogram_ref ? slot - s->histogram_ref : 0u);
    } else if (s->count == MABY_PERF_MON_WARMUP) {
        s->histogram_ref = histo_log_slot(s->min / 2u);
        s->histogram_unit = 0;
        s->min = UINT64_MAX;
        s->max = 0;
    }
}

MABY_RET maby_perf_mon_histo_config(MABY_PERF_MON_HDL* hdl, MABY_PERF_MON_STATICS_T stat, uint64_t center) {
    if (hdl == NULL || hdl->first < 0) return MABY_ERR;
    if ((int)stat < hdl->first || (int)stat > hdl->last) return MABY_ERR;

    MABY_PERF_STATIC* s = &hdl->local->stat[stat];

    maby_perf_mon_histo_reset(s);

    if (center > HISTO_END * s->histogram_unit) return MABY_ERR;
    if (center > s->histogram_ref) s->histogram_ref = (uint32_t)center;

    maby_perf_mon_flush(hdl);

    return MABY_OK;
}

static uint64_t histo_scale(uint64_t ticks) {
    uint32_t res = maby_tim_resolution_ns();
    uint64_t ns = ticks * res;

    return res < 1000u ? ns : ns / 1000u;
}

static void histo_line_add(char* line, size_t* len, const char* fmt, uint64_t v) {
    if (*len + HISTO_ENTRY_LEN > HISTO_LINE_LEN) {
        maby_uart_write(line, *len);
        *len = 0;
    }

    int n = snprintf(line + *len, HISTO_LINE_LEN - *len, fmt, v);
    if (n < 0) return;

    *len += (size_t)n;
}

static void histo_line_out(char* line, size_t len) {
    line[len++] = '\n';
    maby_uart_write(line, len);
}

static void histo_print_value(const char* name, const char* kind, uint64_t v) {
    char line[HISTO_ENTRY_LEN + 1];
    int n = snprintf(line, HISTO_ENTRY_LEN, "%s %s;%" PRIu64, name, kind, v);

    if (n < 0 || n >= (int)HISTO_ENTRY_LEN) return;

    histo_line_out(line, (size_t)n);
}

static void histo_print_stat(const char* name, const MABY_PERF_STATIC* s, bool time) {
    char line[HISTO_LINE_LEN + 1];
    size_t len = 0;
    uint64_t lo;
    uint64_t hi;

    if (name == NULL) name = "?";

    for (uint32_t i = 0; histo_range(s, i, &lo, &hi); i++) {
        if (time) {
            lo = histo_scale(lo);
            hi = histo_scale(hi);
        }

        histo_line_add(line, &len, ";%" PRIu64, lo);
        histo_line_add(line, &len, "..%" PRIu64, hi > 0u ? hi - 1u : 0u);
    }
    histo_line_out(line, len);

    len = (size_t)snprintf(line, HISTO_LINE_LEN, "%s", name);
    for (uint32_t i = 0; histo_range(s, i, &lo, &hi); i++) {
        histo_line_add(line, &len, ";%" PRIu64, s->histogram[i]);
    }
    histo_line_out(line, len);

    histo_print_value(name, "MIN", time ? histo_scale(s->min) : s->min);
    histo_print_value(name, "MAX", time ? histo_scale(s->max) : s->max);
}

void maby_perf_mon_histo_print(MABY_PERF_MON_HDL* hdl) {
    if (hdl == NULL || hdl->mon == NULL) return;

    maby_perf_mon_flush(hdl);

    for (int i = 0; i < (int)MABY_PERF_MON_COUNT; i++) {
        MABY_PERF_STATIC s;

        maby_mtx_lock(hdl->mtx);
        s = hdl->mon->stat[i];
        maby_mtx_unlock(hdl->mtx);

        if (s.count <= MABY_PERF_MON_WARMUP) continue;

        histo_print_stat(histo_name[i], &s, true);
    }

    for (uint32_t i = 0; i < hdl->pmu_count; i++) {
        if (hdl->pmu_stat[i].count <= MABY_PERF_MON_WARMUP) continue;

        histo_print_stat(maby_pmu_name(hdl->pmu, i), &hdl->pmu_stat[i], false);
    }
}

#endif
