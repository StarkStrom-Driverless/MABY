#ifndef _MABY_PERF_MON_PRIV_H_
#define _MABY_PERF_MON_PRIV_H_

#include "maby_perf_mon.h"
#include "otl_tui.h"

#include <stdbool.h>

#define MABY_PERF_MON_TUI_CAN_COUNT 8
#define MABY_PERF_MON_TUI_MODEL_COUNT 4
#define MABY_PERF_MON_TUI_CAN_VALUES 2
#define MABY_PERF_MON_TUI_COLUMNS 3
#define MABY_PERF_MON_TUI_CAN_TIMES 3
#define MABY_PERF_MON_TUI_CAN_INFOS 5
#define MABY_PERF_MON_TUI_HELP_COUNT 6
#define MABY_PERF_MON_TUI_INFO_COUNT 5

typedef struct {
    OTL_TUI_WIDGET background;
    OTL_TUI_WIDGET top_line;
    OTL_TUI_WIDGET bottom_line;
    OTL_TUI_WIDGET time_label;
    OTL_TUI_WIDGET time_value;
    OTL_TUI_WIDGET time_unit;
} MABY_PERF_MON_TUI_BASE;

typedef struct {
    OTL_TUI_WIDGET group;
    OTL_TUI_WIDGET line;
    int can_rows;
    uint8_t can_id[MABY_PERF_MON_TUI_CAN_COUNT];
    OTL_TUI_WIDGET header_can[MABY_PERF_MON_TUI_COLUMNS];
    OTL_TUI_WIDGET header_model[MABY_PERF_MON_TUI_COLUMNS];
    OTL_TUI_WIDGET label_can[MABY_PERF_MON_TUI_CAN_COUNT];
    OTL_TUI_WIDGET value_can[MABY_PERF_MON_TUI_CAN_COUNT][MABY_PERF_MON_TUI_CAN_VALUES];
    OTL_TUI_WIDGET status_can[MABY_PERF_MON_TUI_CAN_COUNT];
    OTL_TUI_WIDGET label_model[MABY_PERF_MON_TUI_MODEL_COUNT];
    OTL_TUI_WIDGET value_model[MABY_PERF_MON_TUI_MODEL_COUNT][MABY_PERF_MON_TUI_COLUMNS];
} MABY_PERF_MON_TUI_OVERVIEW;

typedef struct {
    OTL_TUI_WIDGET group;
    OTL_TUI_WIDGET title;
    OTL_TUI_WIDGET line;
    OTL_TUI_WIDGET header[MABY_PERF_MON_TUI_COLUMNS];
    OTL_TUI_WIDGET label_time[MABY_PERF_MON_TUI_CAN_TIMES];
    OTL_TUI_WIDGET value_time[MABY_PERF_MON_TUI_CAN_TIMES][MABY_PERF_MON_TUI_COLUMNS];
    OTL_TUI_WIDGET label_info[MABY_PERF_MON_TUI_CAN_INFOS];
    OTL_TUI_WIDGET value_rx;
    OTL_TUI_WIDGET value_tx;
    OTL_TUI_WIDGET value_state;
    OTL_TUI_WIDGET value_error;
    OTL_TUI_WIDGET value_dropped;
} MABY_PERF_MON_TUI_CAN;

typedef struct {
    OTL_TUI_WIDGET group;
    OTL_TUI_WIDGET label[MABY_PERF_MON_TUI_INFO_COUNT];
    OTL_TUI_WIDGET value[MABY_PERF_MON_TUI_INFO_COUNT];
} MABY_PERF_MON_TUI_INFO;

typedef struct {
    OTL_TUI_WIDGET group;
    OTL_TUI_WIDGET title;
    OTL_TUI_WIDGET header[MABY_PERF_MON_TUI_COLUMNS];
    OTL_TUI_WIDGET label[MABY_PMU_MAX_CHANNELS];
    OTL_TUI_WIDGET value[MABY_PMU_MAX_CHANNELS][MABY_PERF_MON_TUI_COLUMNS];
} MABY_PERF_MON_TUI_PMU;

typedef struct {
    OTL_TUI_WIDGET line;
    OTL_TUI_WIDGET text[MABY_PERF_MON_TUI_HELP_COUNT];
} MABY_PERF_MON_TUI_HELP;

typedef struct {
    OTL_TUI_INPUT overview;
    OTL_TUI_INPUT can[MABY_PERF_MON_TUI_CAN_COUNT];
    OTL_TUI_INPUT info;
    OTL_TUI_INPUT pmu[2];
    OTL_TUI_INPUT quit;
} MABY_PERF_MON_TUI_INPUTS;

typedef struct {
    uint32_t can_present;
    MABY_PERF_MON_TUI_BASE base;
    MABY_PERF_MON_TUI_OVERVIEW overview;
    MABY_PERF_MON_TUI_CAN can[MABY_PERF_MON_TUI_CAN_COUNT];
    MABY_PERF_MON_TUI_INFO info;
    MABY_PERF_MON_TUI_PMU pmu;
    MABY_PERF_MON_TUI_HELP help;
    MABY_PERF_MON_TUI_INPUTS inputs;
} MABY_PERF_MON_TUI;

void maby_perf_mon_flush(MABY_PERF_MON_HDL* hdl);

#if MABY_PERF_MON_HISTOGRAM
void maby_perf_mon_histo_reset(MABY_PERF_STATIC* s);
void maby_perf_mon_histo_update(MABY_PERF_STATIC* s, uint64_t val);
void maby_perf_mon_histo_pmu_update(MABY_PERF_STATIC* s, uint64_t val);
#else
static inline void maby_perf_mon_histo_reset(MABY_PERF_STATIC* s) {}
static inline void maby_perf_mon_histo_update(MABY_PERF_STATIC* s, uint64_t val) {}
#endif

bool maby_perf_mon_tui_create(MABY_PERF_MON_HDL* hdl);
void maby_perf_mon_tui_free(MABY_PERF_MON_HDL* hdl);
void maby_perf_mon_tui_update(MABY_PERF_MON_HDL* hdl);

#endif
