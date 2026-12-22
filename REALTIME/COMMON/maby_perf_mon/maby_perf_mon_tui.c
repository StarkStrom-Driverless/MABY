#include "tgtcfg.h"

#if MABY_TGTCFG_PERF_MON

#define OTL_TUI_IMPLEMENTATION
#include "maby_perf_mon_priv.h"
#include "maby_mem.h"
#include "maby_uart.h"
#include "maby_hw_info.h"
#include "maby_plat_info.h"
#include "maby_info.h"
#include "maby_tim.h"
#include "maby_tgtcfg.h"

#include <inttypes.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>

#define TUI_LABEL_X0 2
#define TUI_LABEL_X1 35
#define TUI_COL_X0 37
#define TUI_COL_W 10
#define TUI_COL_STEP 11
#define TUI_LINE_X1 68
#define TUI_PAGE_Y 2
#define TUI_STATE_W 11

#define TUI_COL_START(c) (TUI_COL_X0 + TUI_COL_STEP * (c))
#define TUI_COL_END(c) (TUI_COL_START(c) + TUI_COL_W - 1)

static MABY_PERF_MON_TUI tui;

static const MABY_PERF_MON_STATICS_T stat_model[MABY_PERF_MON_TUI_MODEL_COUNT] = {
    MABY_PERF_MON_MCI,
    MABY_PERF_MON_MTJ,
    MABY_PERF_MON_MET,
    MABY_PERF_MON_MXET
};

static const MABY_PERF_MON_STATICS_T stat_can_time[MABY_PERF_MON_TUI_CAN_TIMES] = {
    MABY_PERF_MON_C0ITTJ,
    MABY_PERF_MON_C0DET,
    MABY_PERF_MON_CxEET
};

static const int stat_can_time_per_channel[MABY_PERF_MON_TUI_CAN_TIMES] = {1, 1, 0};

static const char* const label_model_text[MABY_PERF_MON_TUI_MODEL_COUNT] = {
    "MCI   Model Cyclic Interval",
    "MTJ   Model Cyclic Jitter",
    "MET   Model Execution Time",
    "XET   XCP Execution Time"
};

static const char* const label_can_time_text[MABY_PERF_MON_TUI_CAN_TIMES] = {
    "ITTJ  Interrupt To Task Jitter",
    "DET   Decode Execution Time",
    "CEET  Encode Execution Time"
};

static const char* const label_can_info_text[MABY_PERF_MON_TUI_CAN_INFOS] = {
    "RX",
    "TX",
    "State",
    "Error-Frames",
    "Dropped"
};

static const char* const header_can_text[MABY_PERF_MON_TUI_COLUMNS] = {"[RX]", "[TX]", "[STATE]"};
static const char* const header_time_text[MABY_PERF_MON_TUI_COLUMNS] = {"[MIN]", "[MAX]", "[CURR]"};

static const char* const label_info_text[MABY_PERF_MON_TUI_INFO_COUNT] = {
    "HARDWARE:",
    "PLATFORM:",
    "COMPILE DATE:",
    "AUTHOR:",
    "E-MAIL:"
};

static const char* const help_text[MABY_PERF_MON_TUI_HELP_COUNT] = {
    "o   Overview",
    "0-7 CAN-Channels",
    "P   Protobuf",
    "i   Info",
    "q   Quit",
    "s   PMU"
};

static void* perf_mon_tui_malloc(size_t size) {
    return maby_mem_calloc(size);
}

static void perf_mon_tui_free(void* mem) {
    maby_mem_free(mem);
}

static void perf_mon_tui_tx(const char* buf, uint32_t len) {
    maby_uart_write(buf, (size_t)len);
}

static void perf_mon_tui_rx(char* buf, uint32_t* len, uint32_t max) {
    size_t n = 0;

    if (maby_uart_read(buf, &n, (size_t)max) != MABY_OK) n = 0;

    *len = (uint32_t)n;
}

static OTL_TUI_WIDGET tui_widget(MABY_PERF_MON_HDL* hdl, OTL_TUI_WIDGET group, OTL_TUI_WIDGET_T type, int x0, int x1, int y) {
    OTL_TUI_WIDGET w = otl_widget_create(hdl->tui, type);
    if (w == NULL) return NULL;

    otl_widget_color_foreground(w, OTL_TUI_COLOR_BRIGHT_WHITE);
    otl_widget_pos(w, (OTL_TUI_POS){.x=x0, .y=y}, (OTL_TUI_POS){.x=x1, .y=y});
    if (group != NULL) otl_widget_ctl(group, w);

    return w;
}

static OTL_TUI_WIDGET tui_text(MABY_PERF_MON_HDL* hdl, OTL_TUI_WIDGET group, int x0, int x1, int y, const char* text) {
    OTL_TUI_WIDGET w = tui_widget(hdl, group, OTL_TUI_WIDGET_TEXT, x0, x1, y);
    if (w == NULL) return NULL;

    otl_widget_ctl(w, text);

    return w;
}

static bool tui_headers(MABY_PERF_MON_HDL* hdl, OTL_TUI_WIDGET group, OTL_TUI_WIDGET* out, const char* const* text, int y) {
    for (int c = 0; c < MABY_PERF_MON_TUI_COLUMNS; c++) {
        out[c] = tui_text(hdl, group, TUI_COL_START(c), TUI_COL_END(c), y, text[c]);
        if (out[c] == NULL) return false;
    }

    return true;
}

static uint32_t tui_can_present_mask(void) {
    uint8_t count = 0;
    uint32_t mask = 0;

    if (maby_tgtcfg(MABY_TGTCFG_CAN_CNT, &count) != MABY_OK) return 0;

    for (int i = 0; i < count; i++) {
        uint8_t id;

        if (maby_tgtcfg(MABY_TGTCFG_CAN_CFG, i, &id, NULL, NULL, NULL) != MABY_OK) continue;
        if (id < MABY_PERF_MON_TUI_CAN_COUNT) mask |= 1u << id;
    }

    return mask;
}

static bool tui_can_present(int ch) {
    return (tui.can_present & (1u << ch)) != 0u;
}

static void tui_show_page(OTL_TUI_HDL* otl, void* args) {
    OTL_TUI_WIDGET page = args;

    (void)otl;

    otl_widget_show(tui.overview.group, false);
    for (int i = 0; i < MABY_PERF_MON_TUI_CAN_COUNT; i++) {
        otl_widget_show(tui.can[i].group, false);
    }
    otl_widget_show(tui.info.group, false);
    otl_widget_show(tui.pmu.group, false);

    otl_widget_show(page, true);
}

static void tui_quit(OTL_TUI_HDL* otl, void* args) {
    (void)otl;

    maby_sem_post((MABY_SEM_HDL*)args);
}

static bool tui_base_design(MABY_PERF_MON_HDL* hdl) {
    MABY_PERF_MON_TUI_BASE* b = &tui.base;

    b->background = otl_widget_create(hdl->tui, OTL_TUI_WIDGET_BACKGROUND);
    if (b->background == NULL) return false;

    b->top_line = otl_widget_create(hdl->tui, OTL_TUI_WIDGET_LINE);
    if (b->top_line == NULL) return false;

    b->bottom_line = otl_widget_create(hdl->tui, OTL_TUI_WIDGET_LINE);
    if (b->bottom_line == NULL) return false;

    otl_widget_color_background(b->background, OTL_TUI_COLOR_BLUE);
    otl_widget_pos(b->background, (OTL_TUI_POS){.x=0, .y=0}, (OTL_TUI_POS){.x=70, .y=25});

    otl_widget_color_background(b->top_line, OTL_TUI_COLOR_WHITE);
    otl_widget_color_foreground(b->top_line, OTL_TUI_COLOR_BLACK);
    otl_widget_ctl(b->top_line, '=');
    otl_widget_pos(b->top_line, (OTL_TUI_POS){.x=0, .y=0}, (OTL_TUI_POS){.x=70, .y=0});

    otl_widget_color_background(b->bottom_line, OTL_TUI_COLOR_WHITE);
    otl_widget_color_foreground(b->bottom_line, OTL_TUI_COLOR_BLACK);
    otl_widget_ctl(b->bottom_line, '=');
    otl_widget_pos(b->bottom_line, (OTL_TUI_POS){.x=0, .y=25}, (OTL_TUI_POS){.x=70, .y=25});

    b->time_label = tui_text(hdl, NULL, 51, 54, 1, "TIME");
    if (b->time_label == NULL) return false;

    b->time_value = tui_widget(hdl, NULL, OTL_TUI_WIDGET_INT, 56, 65, 1);
    if (b->time_value == NULL) return false;

    b->time_unit = tui_text(hdl, NULL, 66, 68, 1, "[s]");
    if (b->time_unit == NULL) return false;

    return true;
}

static bool tui_overview_design(MABY_PERF_MON_HDL* hdl) {
    MABY_PERF_MON_TUI_OVERVIEW* o = &tui.overview;
    char label[16];

    o->group = otl_widget_create(hdl->tui, OTL_TUI_WIDGET_GROUP);
    if (o->group == NULL) return false;

    if (!tui_headers(hdl, o->group, o->header_can, header_can_text, TUI_PAGE_Y + 1)) return false;
    if (!tui_headers(hdl, o->group, o->header_model, header_time_text, TUI_PAGE_Y + 12)) return false;

    o->can_rows = 0;

    for (int ch = 0; ch < MABY_PERF_MON_TUI_CAN_COUNT; ch++) {
        if (!tui_can_present(ch)) continue;

        int r = o->can_rows++;
        int y = TUI_PAGE_Y + 2 + r;

        o->can_id[r] = (uint8_t)ch;

        snprintf(label, sizeof(label), "CAN %d", ch);
        o->label_can[r] = tui_text(hdl, o->group, TUI_LABEL_X0, TUI_LABEL_X1, y, label);
        if (o->label_can[r] == NULL) return false;

        for (int v = 0; v < MABY_PERF_MON_TUI_CAN_VALUES; v++) {
            o->value_can[r][v] = tui_widget(hdl, o->group, OTL_TUI_WIDGET_INT, TUI_COL_START(v), TUI_COL_END(v), y);
            if (o->value_can[r][v] == NULL) return false;
        }

        o->status_can[r] = tui_text(hdl, o->group, TUI_COL_START(2), TUI_COL_START(2) + TUI_STATE_W - 1, y, "UNAVAILABLE");
        if (o->status_can[r] == NULL) return false;
    }

    o->line = tui_widget(hdl, o->group, OTL_TUI_WIDGET_LINE, TUI_LABEL_X0, TUI_LINE_X1, TUI_PAGE_Y + 11);
    if (o->line == NULL) return false;

    for (int i = 0; i < MABY_PERF_MON_TUI_MODEL_COUNT; i++) {
        o->label_model[i] = tui_text(hdl, o->group, TUI_LABEL_X0, TUI_LABEL_X1, TUI_PAGE_Y + 13 + i, label_model_text[i]);
        if (o->label_model[i] == NULL) return false;

        for (int v = 0; v < MABY_PERF_MON_TUI_COLUMNS; v++) {
            o->value_model[i][v] = tui_widget(hdl, o->group, OTL_TUI_WIDGET_INT, TUI_COL_START(v), TUI_COL_END(v), TUI_PAGE_Y + 13 + i);
            if (o->value_model[i][v] == NULL) return false;
        }
    }

    return true;
}

static bool tui_can_design(MABY_PERF_MON_HDL* hdl, int ch) {
    MABY_PERF_MON_TUI_CAN* c = &tui.can[ch];
    char title[16];

    c->group = otl_widget_create(hdl->tui, OTL_TUI_WIDGET_GROUP);
    if (c->group == NULL) return false;
    otl_widget_show(c->group, false);

    snprintf(title, sizeof(title), "CAN %d", ch);
    c->title = tui_text(hdl, c->group, TUI_LABEL_X0, TUI_LABEL_X1, TUI_PAGE_Y + 1, title);
    if (c->title == NULL) return false;

    if (!tui_headers(hdl, c->group, c->header, header_time_text, TUI_PAGE_Y + 1)) return false;

    for (int i = 0; i < MABY_PERF_MON_TUI_CAN_TIMES; i++) {
        c->label_time[i] = tui_text(hdl, c->group, TUI_LABEL_X0, TUI_LABEL_X1, TUI_PAGE_Y + 2 + i, label_can_time_text[i]);
        if (c->label_time[i] == NULL) return false;

        for (int v = 0; v < MABY_PERF_MON_TUI_COLUMNS; v++) {
            c->value_time[i][v] = tui_widget(hdl, c->group, OTL_TUI_WIDGET_INT, TUI_COL_START(v), TUI_COL_END(v), TUI_PAGE_Y + 2 + i);
            if (c->value_time[i][v] == NULL) return false;
        }
    }

    c->line = tui_widget(hdl, c->group, OTL_TUI_WIDGET_LINE, TUI_LABEL_X0, TUI_LINE_X1, TUI_PAGE_Y + 6);
    if (c->line == NULL) return false;

    for (int i = 0; i < MABY_PERF_MON_TUI_CAN_INFOS; i++) {
        c->label_info[i] = tui_text(hdl, c->group, TUI_LABEL_X0, TUI_LABEL_X1, TUI_PAGE_Y + 8 + i, label_can_info_text[i]);
        if (c->label_info[i] == NULL) return false;
    }

    c->value_rx = tui_widget(hdl, c->group, OTL_TUI_WIDGET_INT, TUI_COL_START(0), TUI_COL_END(0), TUI_PAGE_Y + 8);
    if (c->value_rx == NULL) return false;

    c->value_tx = tui_widget(hdl, c->group, OTL_TUI_WIDGET_INT, TUI_COL_START(0), TUI_COL_END(0), TUI_PAGE_Y + 9);
    if (c->value_tx == NULL) return false;

    c->value_state = tui_text(hdl, c->group, TUI_COL_START(0), TUI_COL_START(0) + TUI_STATE_W - 1, TUI_PAGE_Y + 10, "UNAVAILABLE");
    if (c->value_state == NULL) return false;

    c->value_error = tui_widget(hdl, c->group, OTL_TUI_WIDGET_INT, TUI_COL_START(0), TUI_COL_END(0), TUI_PAGE_Y + 11);
    if (c->value_error == NULL) return false;

    c->value_dropped = tui_widget(hdl, c->group, OTL_TUI_WIDGET_INT, TUI_COL_START(0), TUI_COL_END(0), TUI_PAGE_Y + 12);
    if (c->value_dropped == NULL) return false;

    return true;
}

static bool tui_info_design(MABY_PERF_MON_HDL* hdl) {
    MABY_PERF_MON_TUI_INFO* f = &tui.info;
    const char* value[MABY_PERF_MON_TUI_INFO_COUNT] = {
        maby_hw_info(),
        maby_plat_info(),
        maby_info_compile_date(),
        maby_info_author(),
        maby_info_email()
    };

    f->group = otl_widget_create(hdl->tui, OTL_TUI_WIDGET_GROUP);
    if (f->group == NULL) return false;
    otl_widget_show(f->group, false);

    for (int i = 0; i < MABY_PERF_MON_TUI_INFO_COUNT; i++) {
        f->label[i] = tui_text(hdl, f->group, TUI_LABEL_X0, 16, TUI_PAGE_Y + 1 + i, label_info_text[i]);
        if (f->label[i] == NULL) return false;

        f->value[i] = tui_text(hdl, f->group, 18, TUI_LINE_X1, TUI_PAGE_Y + 1 + i, value[i]);
        if (f->value[i] == NULL) return false;
    }

    return true;
}

static bool tui_pmu_design(MABY_PERF_MON_HDL* hdl) {
    MABY_PERF_MON_TUI_PMU* p = &tui.pmu;

    p->group = otl_widget_create(hdl->tui, OTL_TUI_WIDGET_GROUP);
    if (p->group == NULL) return false;
    otl_widget_show(p->group, false);

    p->title = tui_text(hdl, p->group, TUI_LABEL_X0, TUI_LABEL_X1, TUI_PAGE_Y + 1, "PMU per Model Cycle");
    if (p->title == NULL) return false;

    if (!tui_headers(hdl, p->group, p->header, header_time_text, TUI_PAGE_Y + 1)) return false;

    for (uint32_t i = 0; i < MABY_PMU_MAX_CHANNELS; i++) {
        int y = TUI_PAGE_Y + 2 + (int)i;

        p->label[i] = tui_text(hdl, p->group, TUI_LABEL_X0, TUI_LABEL_X1, y, "");
        if (p->label[i] == NULL) return false;

        for (int v = 0; v < MABY_PERF_MON_TUI_COLUMNS; v++) {
            p->value[i][v] = tui_text(hdl, p->group, TUI_COL_START(v), TUI_COL_END(v), y, "");
            if (p->value[i][v] == NULL) return false;
        }
    }

    return true;
}

static bool tui_help_design(MABY_PERF_MON_HDL* hdl) {
    MABY_PERF_MON_TUI_HELP* p = &tui.help;

    p->line = tui_widget(hdl, NULL, OTL_TUI_WIDGET_LINE, TUI_LABEL_X0, TUI_LINE_X1, 19);
    if (p->line == NULL) return false;

    for (int i = 0; i < MABY_PERF_MON_TUI_HELP_COUNT; i++) {
        int x0 = (i % 2 == 0) ? TUI_LABEL_X0 : TUI_COL_X0;
        int x1 = (i % 2 == 0) ? TUI_LABEL_X1 : TUI_LINE_X1;

        p->text[i] = tui_text(hdl, NULL, x0, x1, 22 + i / 2, help_text[i]);
        if (p->text[i] == NULL) return false;
    }

    return true;
}

static bool tui_input_design(MABY_PERF_MON_HDL* hdl) {
    MABY_PERF_MON_TUI_INPUTS* in = &tui.inputs;

    in->overview = otl_input_create(hdl->tui, 'o', tui_show_page, tui.overview.group);
    if (in->overview == NULL) return false;

    for (int i = 0; i < MABY_PERF_MON_TUI_CAN_COUNT; i++) {
        if (!tui_can_present(i)) continue;

        in->can[i] = otl_input_create(hdl->tui, (char)('0' + i), tui_show_page, tui.can[i].group);
        if (in->can[i] == NULL) return false;
    }

    in->info = otl_input_create(hdl->tui, 'i', tui_show_page, tui.info.group);
    if (in->info == NULL) return false;

    for (int i = 0; i < 2; i++) {
        in->pmu[i] = otl_input_create(hdl->tui, "sS"[i], tui_show_page, tui.pmu.group);
        if (in->pmu[i] == NULL) return false;
    }

    if (hdl->quit != NULL) {
        in->quit = otl_input_create(hdl->tui, 'q', tui_quit, hdl->quit);
        if (in->quit == NULL) return false;
    }

    return true;
}

bool maby_perf_mon_tui_create(MABY_PERF_MON_HDL* hdl) {
    if (hdl == NULL) goto err_1;

    hdl->tui = maby_mem_calloc(sizeof(OTL_TUI_HDL));
    if (hdl->tui == NULL) goto err_1;

    if (!otl_tui_create(hdl->tui, perf_mon_tui_malloc, perf_mon_tui_free, perf_mon_tui_tx, perf_mon_tui_rx)) goto err_2;

    tui.can_present = tui_can_present_mask();

    if (!tui_base_design(hdl)) goto err_3;

    if (!tui_overview_design(hdl)) goto err_3;

    for (int i = 0; i < MABY_PERF_MON_TUI_CAN_COUNT; i++) {
        if (!tui_can_present(i)) continue;
        if (!tui_can_design(hdl, i)) goto err_3;
    }

    if (!tui_info_design(hdl)) goto err_3;

    if (!tui_pmu_design(hdl)) goto err_3;

    if (!tui_help_design(hdl)) goto err_3;

    if (!tui_input_design(hdl)) goto err_3;

    return true;

err_3:
    otl_tui_free(hdl->tui);
    memset(&tui, 0, sizeof(tui));
err_2:
    maby_mem_free(hdl->tui);
    hdl->tui = NULL;
err_1:
    return false;
}

void maby_perf_mon_tui_free(MABY_PERF_MON_HDL* hdl) {
    if (hdl == NULL || hdl->tui == NULL) return;

    otl_tui_free(hdl->tui);
    maby_mem_free(hdl->tui);
    hdl->tui = NULL;

    memset(&tui, 0, sizeof(tui));
}

static int tui_clamp(uint64_t v) {
    return v > (uint64_t)INT_MAX ? INT_MAX : (int)v;
}

static int tui_scale(uint64_t ticks) {
    uint32_t res = maby_tim_resolution_ns();
    uint64_t ns = ticks * res;

    return tui_clamp(res < 1000u ? ns : ns / 1000u);
}

static void tui_stat_read(MABY_PERF_MON_HDL* hdl, int idx, MABY_PERF_STATIC* out) {
    maby_mtx_lock(hdl->mtx);
    *out = hdl->mon->stat[idx];
    maby_mtx_unlock(hdl->mtx);
}

static void tui_stat_show(MABY_PERF_MON_HDL* hdl, int idx, OTL_TUI_WIDGET* w) {
    MABY_PERF_STATIC s;

    tui_stat_read(hdl, idx, &s);

    if (s.count <= MABY_PERF_MON_WARMUP) {
        otl_widget_ctl(w[0], 0);
        otl_widget_ctl(w[1], 0);
        otl_widget_ctl(w[2], 0);
        return;
    }

    otl_widget_ctl(w[0], tui_scale(s.min));
    otl_widget_ctl(w[1], tui_scale(s.max));
    otl_widget_ctl(w[2], tui_scale(s.last));
}

static void tui_update_time(void) {
    uint64_t ns = maby_tim_get() * maby_tim_resolution_ns();

    otl_widget_ctl(tui.base.time_value, tui_clamp(ns / 1000000000u));
}

static bool tui_can_status(MABY_PERF_MON_HDL* hdl, int ch, MABY_CAN_LL_STATUS* status) {
    if (!(hdl->mon->can_available & (1u << ch))) return false;
    if (!(hdl->mon->can_status_valid & (1u << ch))) return false;

    *status = hdl->mon->can_status[ch];

    return true;
}

static const char* tui_can_state(MABY_PERF_MON_HDL* hdl, int ch, const MABY_CAN_LL_STATUS* status) {
    if (!(hdl->mon->can_available & (1u << ch))) return "UNAVAILABLE";
    if (status == NULL) return "OFF";

    switch (status->states) {
        case MABY_CAN_LL_ON:      return "ON";
        case MABY_CAN_LL_WARNING: return "WARNING";
        case MABY_CAN_LL_PASSIVE: return "PASSIVE";
        case MABY_CAN_LL_BUSOFF:  return "BUS-OFF";
        default:                  return "OFF";
    }
}

static void tui_update_overview(MABY_PERF_MON_HDL* hdl) {
    for (int i = 0; i < MABY_PERF_MON_TUI_MODEL_COUNT; i++) {
        tui_stat_show(hdl, stat_model[i], tui.overview.value_model[i]);
    }

    for (int r = 0; r < tui.overview.can_rows; r++) {
        int ch = tui.overview.can_id[r];
        MABY_CAN_LL_STATUS s = {0};
        bool valid = tui_can_status(hdl, ch, &s);

        otl_widget_ctl(tui.overview.value_can[r][0], tui_clamp(s.rx_cnt));
        otl_widget_ctl(tui.overview.value_can[r][1], tui_clamp(s.tx_cnt));
        otl_widget_ctl(tui.overview.status_can[r], tui_can_state(hdl, ch, valid ? &s : NULL));
    }
}

static void tui_update_can(MABY_PERF_MON_HDL* hdl) {
    for (int ch = 0; ch < MABY_PERF_MON_TUI_CAN_COUNT; ch++) {
        MABY_PERF_MON_TUI_CAN* c = &tui.can[ch];

        if (c->group == NULL) continue;

        MABY_CAN_LL_STATUS s = {0};
        bool valid = tui_can_status(hdl, ch, &s);

        otl_widget_ctl(c->value_rx, tui_clamp(s.rx_cnt));
        otl_widget_ctl(c->value_tx, tui_clamp(s.tx_cnt));
        otl_widget_ctl(c->value_error, tui_clamp(s.error_cnt));
        otl_widget_ctl(c->value_dropped, tui_clamp(s.dropped_cnt));
        otl_widget_ctl(c->value_state, tui_can_state(hdl, ch, valid ? &s : NULL));

        for (int i = 0; i < MABY_PERF_MON_TUI_CAN_TIMES; i++) {
            int idx = stat_can_time[i] + (stat_can_time_per_channel[i] ? ch : 0);
            tui_stat_show(hdl, idx, c->value_time[i]);
        }
    }
}

static void tui_update_pmu(MABY_PERF_MON_HDL* hdl) {
    char text[24];

    for (uint32_t i = 0; i < MABY_PMU_MAX_CHANNELS; i++) {
        const char* name = maby_pmu_name(hdl->pmu, i);
        MABY_PMU_VALUES s;

        if (name == NULL) break;

        otl_widget_ctl(tui.pmu.label[i], name);

        bool valid = maby_pmu_get(hdl->pmu, i, &s) == MABY_OK;
        const uint64_t values[MABY_PERF_MON_TUI_COLUMNS] = {s.min, s.max, s.current};

        for (int v = 0; v < MABY_PERF_MON_TUI_COLUMNS; v++) {
            if (valid) snprintf(text, sizeof(text), "%" PRIu64, values[v]);
            otl_widget_ctl(tui.pmu.value[i][v], valid ? text : "-");
        }
    }
}

void maby_perf_mon_tui_update(MABY_PERF_MON_HDL* hdl) {
    if (hdl == NULL || hdl->tui == NULL || hdl->mon == NULL) return;

    tui_update_time();
    tui_update_overview(hdl);
    tui_update_can(hdl);
    tui_update_pmu(hdl);

    otl_update(hdl->tui);
}

#endif
