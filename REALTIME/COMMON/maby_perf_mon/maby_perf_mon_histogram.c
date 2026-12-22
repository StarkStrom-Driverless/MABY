#include "maby_perf_mon.h"
#include "maby_perf_mon_priv.h"
#include "maby_uart.h"
#include "maby_tim.h"

#include <inttypes.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#define HISTO_LINE_LEN 1024u
#define HISTO_ENTRY_LEN 48u
#define HISTO_MAX_RESOLUTION 0x80000000u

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

void maby_perf_mon_histo_reset(MABY_PERF_STATIC* s) {
    for (size_t i = 0; i < MABY_PERF_MON_HISTOGRAM_DEPTH; i++) {
        s->histogram[i] = 0;
    }

    s->histogram_offset = 0;
    s->histogram_resolution = 10;
}

void maby_perf_mon_histo_update(MABY_PERF_STATIC* s, uint64_t val) {
    uint64_t bucket = 0;

    if (val > s->histogram_offset) {
        bucket = (val - s->histogram_offset) / s->histogram_resolution;
    }

    if (bucket >= MABY_PERF_MON_HISTOGRAM_DEPTH) {
        bucket = MABY_PERF_MON_HISTOGRAM_DEPTH - 1;
    }

    s->histogram[bucket]++;
}

static bool histo_covers(const MABY_PERF_STATIC* s, uint64_t val) {
    if (val < s->histogram_offset) return false;

    return (val - s->histogram_offset) / s->histogram_resolution < MABY_PERF_MON_HISTOGRAM_DEPTH;
}

static void histo_widen(MABY_PERF_STATIC* s, bool down) {
    const uint64_t offset = s->histogram_offset;
    const uint64_t width = s->histogram_resolution;
    const uint64_t odd = (offset / width) & 1u;
    uint64_t start = offset;

    if (down) {
        uint64_t span = (MABY_PERF_MON_HISTOGRAM_DEPTH - 1u) * width;
        start = offset > span ? offset - span : 0u;
    }

    for (size_t i = 0; i < MABY_PERF_MON_HISTOGRAM_DEPTH; i++) {
        uint64_t n = s->histogram[i];
        s->histogram[i] = 0;
        s->histogram[(i + odd) / 2u] += n;
    }

    size_t shift = (size_t)(offset / (2u * width) - start / (2u * width));
    memmove(&s->histogram[shift], &s->histogram[0], (MABY_PERF_MON_HISTOGRAM_DEPTH - shift) * sizeof(s->histogram[0]));
    memset(&s->histogram[0], 0, shift * sizeof(s->histogram[0]));

    s->histogram_offset = start / (2u * width) * (2u * width);
    s->histogram_resolution = (uint32_t)(2u * width);
}

void maby_perf_mon_histo_auto_update(MABY_PERF_STATIC* s, uint64_t val) {
    if (s->count == 0u) {
        s->histogram_offset = val > MABY_PERF_MON_HISTOGRAM_DEPTH / 2u ? val - MABY_PERF_MON_HISTOGRAM_DEPTH / 2u : 0u;
        s->histogram_resolution = 1u;
    }

    while (!histo_covers(s, val) && s->histogram_resolution < HISTO_MAX_RESOLUTION) {
        histo_widen(s, val < s->histogram_offset);
    }

    maby_perf_mon_histo_update(s, val);
    s->count++;
}

MABY_RET maby_perf_mon_histo_config(MABY_PERF_MON_HDL* hdl, MABY_PERF_MON_STATICS_T stat, uint64_t offset, uint32_t resolution) {
    if (hdl == NULL || hdl->first < 0) return MABY_ERR;
    if ((int)stat < hdl->first || (int)stat > hdl->last) return MABY_ERR;
    if (resolution == 0u) return MABY_ERR;

    MABY_PERF_STATIC* s = &hdl->local->stat[stat];

    for (size_t i = 0; i < MABY_PERF_MON_HISTOGRAM_DEPTH; i++) {
        s->histogram[i] = 0;
    }

    s->histogram_offset = offset;
    s->histogram_resolution = resolution;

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

static void histo_print_stat(const char* name, const MABY_PERF_STATIC* s, bool time) {
    char line[HISTO_LINE_LEN + 1];
    size_t len = 0;
    uint64_t width = s->histogram_resolution;

    for (size_t i = 0; i < MABY_PERF_MON_HISTOGRAM_DEPTH; i++) {
        uint64_t lo = s->histogram_offset + i * width;
        uint64_t hi = lo + width;

        if (time) {
            lo = histo_scale(lo);
            hi = histo_scale(hi);
        }

        histo_line_add(line, &len, ";%" PRIu64, lo);
        histo_line_add(line, &len, "..%" PRIu64, hi > 0u ? hi - 1u : 0u);
    }
    histo_line_out(line, len);

    len = (size_t)snprintf(line, HISTO_LINE_LEN, "%s", name != NULL ? name : "?");
    for (size_t i = 0; i < MABY_PERF_MON_HISTOGRAM_DEPTH; i++) {
        histo_line_add(line, &len, ";%" PRIu64, s->histogram[i]);
    }
    histo_line_out(line, len);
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
        if (hdl->pmu_stat[i].count == 0u) continue;

        histo_print_stat(maby_pmu_name(hdl->pmu, i), &hdl->pmu_stat[i], false);
    }
}
