#include "tgtcfg.h"

#if MABY_TGTCFG_PERF_MON

#include "maby_perf_mon.h"
#include "maby_mem.h"
#include "maby_print.h"

#include "maby_perf_mon_priv.h"

#include <stddef.h>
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

static void* perf_mon_task(MABY_THREAD_HDL* self, void* arg) {
    MABY_PERF_MON_HDL* hdl = arg;

    MABY_PRINT(MABY_LOG_INFO, "Startet perf mon task");

    while (maby_thread_sleep(self, MABY_PERF_MON_PRINT_MS)) {
        maby_perf_mon_tui_update(hdl);
    }

    return NULL;
}

static void perf_mon_reset(MABY_PERF_STATIC* stat) {
    maby_perf_mon_histo_reset(stat);

    stat->count = 0;
    stat->min = UINT64_MAX;
    stat->max = 0;
    stat->last = 0;
    atomic_store(&stat->ts, 0);
}

static uint32_t perf_mon_can_available(const MABY_CLI_HDL* cli) {
    static const MABY_CLI_OPTION_T types[] = {MABY_CLI_OPTION_CAN, MABY_CLI_OPTION_CANFD};
    uint32_t mask = 0;

    if (cli == NULL) return 0;

    for (size_t t = 0; t < sizeof(types) / sizeof(types[0]); t++) {
        const MABY_CLI_OPTION_NODE* node = maby_cli_next(cli, types[t], NULL);

        for (; node != NULL; node = maby_cli_next(cli, types[t], node)) {
            if (node->option.can.channel < 32u) mask |= 1u << node->option.can.channel;
        }
    }

    return mask;
}

void maby_perf_mon_flush(MABY_PERF_MON_HDL* hdl) {
    if (hdl->first < 0) return;

    memcpy(&hdl->mon->stat[hdl->first], &hdl->local->stat[hdl->first],
           (size_t)(hdl->last - hdl->first + 1) * sizeof(MABY_PERF_STATIC));
}

MABY_RET maby_perf_mon_can_status(MABY_PERF_MON_HDL* hdl, uint8_t channel, const MABY_CAN_LL_STATUS* status) {
    if (hdl == NULL || hdl->mon == NULL || status == NULL) return MABY_ERR;
    if (channel >= MABY_PERF_MON_CAN_CHANNELS) return MABY_ERR;

    hdl->mon->can_status[channel] = *status;
    hdl->mon->can_status_valid |= 1u << channel;

    return MABY_OK;
}

#if MABY_PERF_MON_HISTOGRAM

MABY_RET maby_perf_mon_pmu_init(MABY_PERF_MON_HDL* hdl) {
    uint32_t count = 0;

    if (hdl == NULL || hdl->pmu == NULL || hdl->pmu_stat != NULL) return MABY_ERR;

    while (maby_pmu_name(hdl->pmu, count) != NULL) count++;
    if (count == 0u) return MABY_ERR;

    hdl->pmu_stat = maby_mem_calloc(count * sizeof(MABY_PERF_STATIC));
    if (hdl->pmu_stat == NULL) {
        MABY_PRINT(MABY_LOG_ERROR, "perf mon: no memory for pmu histograms");
        return MABY_ERR;
    }

    for (uint32_t i = 0; i < count; i++) {
        perf_mon_reset(&hdl->pmu_stat[i]);
    }

    hdl->pmu_count = count;

    return MABY_OK;
}

MABY_RET maby_perf_mon_pmu_update(MABY_PERF_MON_HDL* hdl) {
    if (hdl == NULL) return MABY_ERR;

    for (uint32_t i = 0; i < hdl->pmu_count; i++) {
        MABY_PMU_VALUES values;

        if (maby_pmu_get(hdl->pmu, i, &values) != MABY_OK) continue;

        maby_perf_mon_histo_pmu_update(&hdl->pmu_stat[i], values.current);
    }

    return MABY_OK;
}

#endif

MABY_PERF_MON_HDL* maby_perf_mon_create(void* shm, MABY_PERF_MON_SOURCE_T src, const MABY_CLI_HDL* cli, MABY_SEM_HDL* quit, MABY_PMU_HDL* pmu) {
    if (shm == NULL) goto err_1;

    MABY_PERF_MON_HDL* hdl = maby_mem_calloc(sizeof(MABY_PERF_MON_HDL));
    if (hdl == NULL) goto err_1;

    hdl->mtx = maby_mtx_create();
    if (hdl->mtx == NULL) goto err_2;

    hdl->local = maby_mem_calloc(sizeof(MABY_PERF_MON));
    if (hdl->local == NULL) goto err_3;

    hdl->src = src;
    hdl->cli = cli;
    hdl->quit = quit;
    hdl->pmu = pmu;
    hdl->mon = (MABY_PERF_MON*)shm;
    hdl->first = -1;
    hdl->last = -1;

    if (perf_mon_range(src, &hdl->first, &hdl->last) == 0) {
        for (int i = hdl->first; i <= hdl->last; i++) {
            perf_mon_reset(&hdl->local->stat[i]);
        }
        maby_perf_mon_flush(hdl);
    }

    if (src == MABY_PERF_MON_CAN) {
        hdl->mon->can_available = perf_mon_can_available(cli);
        hdl->mon->can_status_valid = 0;
        memset(hdl->mon->can_status, 0, sizeof(hdl->mon->can_status));
    }

    if (src == MABY_PERF_MON_MODEL) {
        if (!maby_perf_mon_tui_create(hdl)) goto err_4;

        hdl->thread = maby_thread_create(MABY_PERF_MON_STACK, 0, perf_mon_task, hdl);
        if (hdl->thread == NULL) goto err_5;
    }

    return hdl;

err_5:
    maby_perf_mon_tui_free(hdl);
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
        maby_thread_destroy(hdl->thread);
    }

    maby_perf_mon_tui_free(hdl);

    if (hdl->src == MABY_PERF_MON_MODEL) maby_perf_mon_histo_print(hdl);

    if (maby_mtx_free(hdl->mtx) != MABY_OK) goto err_1;
    maby_mem_free(hdl->pmu_stat);
    maby_mem_free(hdl->local);
    maby_mem_free(hdl);

    return MABY_OK;

err_1:
    return MABY_ERR;
}

#endif
