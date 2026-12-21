#include "maby_perf_mon.h"
#include "maby_perf_mon_priv.h"
#include "maby_uart.h"
#include "maby_tim.h"

#include <inttypes.h>
#include <stddef.h>
#include <stdio.h>

#define HISTO_LINE_LEN 1024u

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
    if (*len >= HISTO_LINE_LEN) return;

    int n = snprintf(line + *len, HISTO_LINE_LEN - *len, fmt, v);
    if (n < 0) return;

    *len += (size_t)n;
    if (*len >= HISTO_LINE_LEN) *len = HISTO_LINE_LEN - 1u;
}

static void histo_line_out(char* line, size_t len) {
    line[len++] = '\n';
    maby_uart_write(line, len);
}

static void histo_print_stat(int idx, const MABY_PERF_STATIC* s) {
    char line[HISTO_LINE_LEN + 1];
    size_t len = 0;
    uint64_t width = s->histogram_resolution;

    for (size_t i = 0; i < MABY_PERF_MON_HISTOGRAM_DEPTH; i++) {
        uint64_t lo = s->histogram_offset + i * width;
        uint64_t hi = histo_scale(lo + width);

        histo_line_add(line, &len, ";%" PRIu64, histo_scale(lo));
        histo_line_add(line, &len, "..%" PRIu64, hi > 0u ? hi - 1u : 0u);
    }
    histo_line_out(line, len);

    len = (size_t)snprintf(line, HISTO_LINE_LEN, "%s", histo_name[idx] != NULL ? histo_name[idx] : "?");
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

        histo_print_stat(i, &s);
    }
}
