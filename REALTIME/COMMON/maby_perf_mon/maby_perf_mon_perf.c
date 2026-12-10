#include "maby_perf_mon.h"
#include "maby_perf_mon_priv.h"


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
        maby_perf_mon_flush(hdl);
    }

    return MABY_OK;

err_1:
    return MABY_ERR;
}

