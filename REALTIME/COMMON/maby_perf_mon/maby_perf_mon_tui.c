#define OTL_TUI_IMPLEMENTATION
#include "maby_perf_mon_priv.h"
#include "maby_mem.h"
#include "maby_uart.h"
#include "maby_hw_info.h"
#include "maby_plat_info.h"
#include "maby_info.h"

#include <stdio.h>
#include <string.h>

#define TUI_LABEL_X0 2
#define TUI_LABEL_X1 35
#define TUI_COL_X0 37
#define TUI_COL_W 10
#define TUI_COL_STEP 11
#define TUI_LINE_X1 68
#define TUI_PAGE_Y 2

#define TUI_COL_START(c) (TUI_COL_X0 + TUI_COL_STEP * (c))
#define TUI_COL_END(c) (TUI_COL_START(c) + TUI_COL_W - 1)

static MABY_PERF_MON_TUI tui;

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
    "Error-Frames"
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
    "i   Info"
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

static void tui_show_page(OTL_TUI_HDL* otl, void* args) {
    OTL_TUI_WIDGET page = args;

    (void)otl;

    otl_widget_show(tui.overview.group, false);
    for (int i = 0; i < MABY_PERF_MON_TUI_CAN_COUNT; i++) {
        otl_widget_show(tui.can[i].group, false);
    }
    otl_widget_show(tui.info.group, false);

    otl_widget_show(page, true);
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

    for (int i = 0; i < MABY_PERF_MON_TUI_CAN_COUNT; i++) {
        snprintf(label, sizeof(label), "CAN %d", i);
        o->label_can[i] = tui_text(hdl, o->group, TUI_LABEL_X0, TUI_LABEL_X1, TUI_PAGE_Y + 2 + i, label);
        if (o->label_can[i] == NULL) return false;

        for (int v = 0; v < MABY_PERF_MON_TUI_CAN_VALUES; v++) {
            o->value_can[i][v] = tui_widget(hdl, o->group, OTL_TUI_WIDGET_INT, TUI_COL_START(v), TUI_COL_END(v), TUI_PAGE_Y + 2 + i);
            if (o->value_can[i][v] == NULL) return false;
        }

        o->status_can[i] = tui_text(hdl, o->group, TUI_COL_START(2), TUI_COL_END(2), TUI_PAGE_Y + 2 + i, "OFF");
        if (o->status_can[i] == NULL) return false;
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

    c->value_state = tui_text(hdl, c->group, TUI_COL_START(0), TUI_COL_END(0), TUI_PAGE_Y + 10, "OFF");
    if (c->value_state == NULL) return false;

    c->value_error = tui_widget(hdl, c->group, OTL_TUI_WIDGET_INT, TUI_COL_START(0), TUI_COL_END(0), TUI_PAGE_Y + 11);
    if (c->value_error == NULL) return false;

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
        in->can[i] = otl_input_create(hdl->tui, (char)('0' + i), tui_show_page, tui.can[i].group);
        if (in->can[i] == NULL) return false;
    }

    in->info = otl_input_create(hdl->tui, 'i', tui_show_page, tui.info.group);
    if (in->info == NULL) return false;

    return true;
}

bool maby_perf_mon_tui_create(MABY_PERF_MON_HDL* hdl) {
    if (hdl == NULL) goto err_1;

    hdl->tui = maby_mem_calloc(sizeof(OTL_TUI_HDL));
    if (hdl->tui == NULL) goto err_1;

    if (!otl_tui_create(hdl->tui, perf_mon_tui_malloc, perf_mon_tui_free, perf_mon_tui_tx, perf_mon_tui_rx)) goto err_2;

    if (!tui_base_design(hdl)) goto err_3;

    if (!tui_overview_design(hdl)) goto err_3;

    for (int i = 0; i < MABY_PERF_MON_TUI_CAN_COUNT; i++) {
        if (!tui_can_design(hdl, i)) goto err_3;
    }

    if (!tui_info_design(hdl)) goto err_3;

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

void maby_perf_mon_tui_update(MABY_PERF_MON_HDL* hdl) {
    if (hdl == NULL || hdl->tui == NULL) return;

    otl_update(hdl->tui);
}
