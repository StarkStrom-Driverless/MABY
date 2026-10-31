#include "maby_perf_mon.h"
#include "maby_mem.h"

#include <stddef.h>

static int perf_mon_range(MABY_PERF_MON_SOURCE_T src, int* first, int* last) {
    switch (src) {
        case MABY_PERF_MON_CAN:
            *first = MABY_PERF_MON_C0IET;
            *last = MABY_PERF_MON_CxEET;
            return 0;

        case MABY_PERF_MON_MODEL:
            *first = MABY_PERF_MON_MCI;
            *last = MABY_PERF_MON_MXET;
            return 0;

        default:
            return -1;
    }
}

static void perf_mon_reset(MABY_PERF_STATIC* stat) {
    for (size_t i = 0; i < MABY_PERF_MON_HISTOGRAM_DEPTH; i++) {
        stat->histogram[i] = 0;
    }

    stat->count = 0;
    stat->min = UINT64_MAX;
    stat->max = 0;
}

MABY_PERF_MON_HDL* maby_perf_mon_create(void* shm, MABY_PERF_MON_SOURCE_T src) {
    if (shm == NULL) goto err_1;

    MABY_PERF_MON_HDL* hdl = maby_mem_calloc(sizeof(MABY_PERF_MON_HDL));
    if (hdl == NULL) goto err_1;

    hdl->mtx = maby_mtx_create();
    if (hdl->mtx == NULL) goto err_2;

    hdl->src = src;
    hdl->mon = (MABY_PERF_MON*)shm;

    int first, last;
    if (perf_mon_range(src, &first, &last) == 0) {
        for (int i = first; i <= last; i++) {
            perf_mon_reset(&hdl->mon->stat[i]);
        }
    }

    return hdl;

err_2:
    maby_mem_free(hdl);
err_1:
    return NULL;
}

MABY_RET maby_perf_mon_free(MABY_PERF_MON_HDL* hdl) {
    if (hdl == NULL) goto err_1;

    if (maby_mtx_free(hdl->mtx) != MABY_OK) goto err_1;
    maby_mem_free(hdl);

    return MABY_OK;

err_1:
    return MABY_ERR;
}

MABY_RET maby_perf_mon_update(MABY_PERF_MON_HDL* hdl, MABY_PERF_MON_STATICS_T stat, uint64_t val) {
    if (hdl == NULL) goto err_1;

    int first, last;
    if (perf_mon_range(hdl->src, &first, &last) != 0) goto err_1;
    if ((int)stat < first || (int)stat > last) goto err_1;

    if (maby_mtx_lock(hdl->mtx) != MABY_OK) goto err_1;

    MABY_PERF_STATIC* s = &hdl->mon->stat[stat];

    uint64_t bucket = val / MABY_PERF_MON_HISTOGRAM_RESOLUTION;
    if (bucket >= MABY_PERF_MON_HISTOGRAM_DEPTH) {
        bucket = MABY_PERF_MON_HISTOGRAM_DEPTH - 1;
    }

    if (val < s->min) s->min = val;
    if (val > s->max) s->max = val;
    s->histogram[bucket]++;
    s->count++;

    maby_mtx_unlock(hdl->mtx);

    return MABY_OK;

err_1:
    return MABY_ERR;
}
