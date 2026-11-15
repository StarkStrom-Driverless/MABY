#include "maby_perf_mon.h"
#include "maby_mem.h"
#include "maby_print.h"
#include "maby_tim.h"

#include <stddef.h>
#include <stdio.h>
#include <string.h>

static int perf_mon_range(MABY_PERF_MON_SOURCE_T src, int* first, int* last) {
    switch (src) {
        case MABY_PERF_MON_CAN:
            *first = MABY_PERF_MON_C0IET;
            *last = MABY_PERF_MON_CxEET;
            return 0;

        case MABY_PERF_MON_MODEL:
            *first = MABY_PERF_MON_MIET;
            *last = MABY_PERF_MON_MXET;
            return 0;

        default:
            return -1;
    }
}

typedef struct {
    const char* abbr;
    const char* name;
    int first;
    int count;
} PERF_MON_GROUP;

static const PERF_MON_GROUP perf_mon_groups[] = {
    {"ITTJ",  "Interrupt To Task Jitter",   MABY_PERF_MON_C0ITTJ, 8},
    {"DET",   "Decode Execution Time",      MABY_PERF_MON_C0DET,  8},
    {"CTIPC", "CAN Trigger IPC Latency",    MABY_PERF_MON_CTIPC,  1},
    {"CxEET", "CAN Encode Execution Time",  MABY_PERF_MON_CxEET,  1},
    {"MCI",   "Model Cycle Interval",       MABY_PERF_MON_MCI,    1},
    {"MTJ",   "Model Trigger Jitter",       MABY_PERF_MON_MTJ,    1},
    {"MET",   "Model Execution Time",       MABY_PERF_MON_MET,    1},
    {"MXET",  "Model Total Execution Time", MABY_PERF_MON_MXET,   1},
};

#define PERF_MON_FMT " %-36s %10s %10s %10s %10s "
#define PERF_MON_FMT_VAL " %-36s %10llu %10llu %10llu %10llu "

static unsigned long long perf_mon_scale(uint64_t ticks) {
    uint64_t ns = ticks * maby_tim_resolution_ns();
    return (unsigned long long)(maby_tim_resolution_ns() < 1000u ? ns : ns / 1000u);
}

static void perf_mon_print_row(uint16_t row, const char* label, const MABY_PERF_STATIC* s) {
    if (s == NULL) {
        maby_print_at_bg(row, 1, MABY_COLOR_WHITE, MABY_COLOR_BLUE, PERF_MON_FMT, label, "", "", "", "");
    } else if (s->count <= MABY_PERF_MON_WARMUP) {
        maby_print_at_bg(row, 1, MABY_COLOR_WHITE, MABY_COLOR_BLUE, PERF_MON_FMT, label, "-", "-", "-", "-");
    } else {
        maby_print_at_bg(row, 1, MABY_COLOR_WHITE, MABY_COLOR_BLUE, PERF_MON_FMT_VAL, label,
                         (unsigned long long)s->count, perf_mon_scale(s->min), perf_mon_scale(s->max), perf_mon_scale(s->last));
    }
}

static void perf_mon_print(MABY_PERF_MON_HDL* hdl) {
    uint16_t row = 2;
    char label[64];

    maby_print_at_bg(1, 1, MABY_COLOR_WHITE, MABY_COLOR_BLUE, PERF_MON_FMT,
                     maby_tim_resolution_ns() < 1000u ? "PERF [ns]" : "PERF [us]", "count", "min", "max", "cur");

    for (size_t g = 0; g < sizeof(perf_mon_groups) / sizeof(perf_mon_groups[0]); g++) {
        const PERF_MON_GROUP* grp = &perf_mon_groups[g];

        snprintf(label, sizeof(label), "%s %s", grp->abbr, grp->name);

        if (grp->count == 1) {
            MABY_PERF_STATIC s;
            maby_mtx_lock(hdl->mtx);
            s = hdl->mon->stat[grp->first];
            maby_mtx_unlock(hdl->mtx);
            perf_mon_print_row(row++, label, &s);
            continue;
        }

        perf_mon_print_row(row++, label, NULL);

        for (int c = 0; c < grp->count; c++) {
            MABY_PERF_STATIC s;
            maby_mtx_lock(hdl->mtx);
            s = hdl->mon->stat[grp->first + c];
            maby_mtx_unlock(hdl->mtx);

            snprintf(label, sizeof(label), "  -> Channel%d", c);
            perf_mon_print_row(row++, label, &s);
        }
    }
}

static void* perf_mon_task(MABY_THREAD_HDL* self, void* arg) {
    MABY_PERF_MON_HDL* hdl = arg;



    MABY_PRINT(MABY_LOG_INFO, "Startet perf mon task");
    maby_sem_timed_wait(hdl->sem, MABY_PERF_MON_PRINT_MS);

    maby_print_clean_screen();
    maby_print_reset_cursor();

    while (hdl->running && maby_thread_alive(self)) {
        perf_mon_print(hdl);
        maby_sem_timed_wait(hdl->sem, MABY_PERF_MON_PRINT_MS);
    }

    return NULL;
}

static void perf_mon_reset(MABY_PERF_STATIC* stat) {
    for (size_t i = 0; i < MABY_PERF_MON_HISTOGRAM_DEPTH; i++) {
        stat->histogram[i] = 0;
    }

    stat->count = 0;
    stat->min = UINT64_MAX;
    stat->max = 0;
    stat->last = 0;
    atomic_store(&stat->ts, 0);
}

static void perf_mon_flush(MABY_PERF_MON_HDL* hdl) {
    if (hdl->first < 0) return;

    memcpy(&hdl->mon->stat[hdl->first], &hdl->local->stat[hdl->first],
           (size_t)(hdl->last - hdl->first + 1) * sizeof(MABY_PERF_STATIC));
}

MABY_PERF_MON_HDL* maby_perf_mon_create(void* shm, MABY_PERF_MON_SOURCE_T src) {
    if (shm == NULL) goto err_1;

    MABY_PERF_MON_HDL* hdl = maby_mem_calloc(sizeof(MABY_PERF_MON_HDL));
    if (hdl == NULL) goto err_1;

    hdl->mtx = maby_mtx_create();
    if (hdl->mtx == NULL) goto err_2;

    hdl->local = maby_mem_calloc(sizeof(MABY_PERF_MON));
    if (hdl->local == NULL) goto err_3;

    hdl->src = src;
    hdl->mon = (MABY_PERF_MON*)shm;
    hdl->first = -1;
    hdl->last = -1;

    if (perf_mon_range(src, &hdl->first, &hdl->last) == 0) {
        for (int i = hdl->first; i <= hdl->last; i++) {
            perf_mon_reset(&hdl->local->stat[i]);
        }
        perf_mon_flush(hdl);
    }

    if (src == MABY_PERF_MON_MODEL) {
        hdl->sem = maby_sem_create(0);
        if (hdl->sem == NULL) goto err_4;

        hdl->running = true;
        hdl->thread = maby_thread_create(MABY_PERF_MON_STACK, 0, perf_mon_task, hdl);
        if (hdl->thread == NULL) goto err_5;
    }

    return hdl;

err_5:
    maby_sem_free(hdl->sem);
err_4:
    maby_mem_free(hdl->local);
err_3:
    maby_mtx_free(hdl->mtx);
err_2:
    maby_mem_free(hdl);
err_1:
    return NULL;
}

MABY_RET maby_perf_mon_free(MABY_PERF_MON_HDL* hdl) {
    if (hdl == NULL) goto err_1;

    if (hdl->thread != NULL) {
        hdl->running = false;
        maby_sem_post(hdl->sem);
        maby_thread_destroy(hdl->thread);
        maby_sem_free(hdl->sem);
    }

    if (maby_mtx_free(hdl->mtx) != MABY_OK) goto err_1;
    maby_mem_free(hdl->local);
    maby_mem_free(hdl);

    return MABY_OK;

err_1:
    return MABY_ERR;
}

MABY_RET maby_perf_mon_update(MABY_PERF_MON_HDL* hdl, MABY_PERF_MON_STATICS_T stat, uint64_t ts) {
    if (hdl == NULL) goto err_1;

    if (hdl->first < 0) goto err_1;
    if ((int)stat < hdl->first || (int)stat > hdl->last) goto err_1;

    MABY_PERF_MON* mon = hdl->local;
    MABY_PERF_MON_STATICS_T prev;


    switch (stat) {
        case MABY_PERF_MON_C0ITTJ: prev = MABY_PERF_MON_C0IET; break;
        case MABY_PERF_MON_C1ITTJ: prev = MABY_PERF_MON_C1IET; break;
        case MABY_PERF_MON_C2ITTJ: prev = MABY_PERF_MON_C2IET; break;
        case MABY_PERF_MON_C3ITTJ: prev = MABY_PERF_MON_C3IET; break;
        case MABY_PERF_MON_C4ITTJ: prev = MABY_PERF_MON_C4IET; break;
        case MABY_PERF_MON_C5ITTJ: prev = MABY_PERF_MON_C5IET; break;
        case MABY_PERF_MON_C6ITTJ: prev = MABY_PERF_MON_C6IET; break;
        case MABY_PERF_MON_C7ITTJ: prev = MABY_PERF_MON_C7IET; break;

        case MABY_PERF_MON_C0DET: prev = MABY_PERF_MON_C0ITTJ; break;
        case MABY_PERF_MON_C1DET: prev = MABY_PERF_MON_C1ITTJ; break;
        case MABY_PERF_MON_C2DET: prev = MABY_PERF_MON_C2ITTJ; break;
        case MABY_PERF_MON_C3DET: prev = MABY_PERF_MON_C3ITTJ; break;
        case MABY_PERF_MON_C4DET: prev = MABY_PERF_MON_C4ITTJ; break;
        case MABY_PERF_MON_C5DET: prev = MABY_PERF_MON_C5ITTJ; break;
        case MABY_PERF_MON_C6DET: prev = MABY_PERF_MON_C6ITTJ; break;
        case MABY_PERF_MON_C7DET: prev = MABY_PERF_MON_C7ITTJ; break;

        case MABY_PERF_MON_CxEET: prev = MABY_PERF_MON_CxEST; break;

        case MABY_PERF_MON_MCI:  prev = MABY_PERF_MON_MCI;  break;
        case MABY_PERF_MON_MTJ:  prev = MABY_PERF_MON_MIET; break;
        case MABY_PERF_MON_MET:  prev = MABY_PERF_MON_MTJ;  break;
        case MABY_PERF_MON_MXET: prev = MABY_PERF_MON_MTJ;  break;

        default:
            atomic_store(&mon->stat[stat].ts, ts);
            return MABY_OK;
    }

    uint64_t start = atomic_load(&mon->stat[prev].ts);
    atomic_store(&mon->stat[stat].ts, ts);

    if (start == 0 || ts < start) return MABY_OK;

    uint64_t val = ts - start;
    MABY_PERF_STATIC* s = &mon->stat[stat];

    uint64_t bucket = val / MABY_PERF_MON_HISTOGRAM_RESOLUTION;
    if (bucket >= MABY_PERF_MON_HISTOGRAM_DEPTH) {
        bucket = MABY_PERF_MON_HISTOGRAM_DEPTH - 1;
    }

    s->last = val;
    s->count++;

    if (s->count > MABY_PERF_MON_WARMUP) {
        if (val < s->min) s->min = val;
        if (val > s->max) s->max = val;
        s->histogram[bucket]++;
    }

    if ((int)stat == hdl->last && ++hdl->flush_cnt >= MABY_PERF_MON_FLUSH_DIV) {
        hdl->flush_cnt = 0;
        perf_mon_flush(hdl);
    }

    return MABY_OK;

err_1:
    return MABY_ERR;
}

