#include "maby_tgtcfg.h"
#include "maby_tgtcfg_table.h"

#include <stdarg.h>
#include <stddef.h>

static MABY_RET tgtcfg_can_cnt(va_list args) {
    uint8_t* count = va_arg(args, uint8_t*);
    if (count == NULL) return MABY_ERR;

    *count = g_maby_tgtcfg.can_cnt;

    return MABY_OK;
}

static MABY_RET tgtcfg_can_cfg(va_list args) {
    int idx = va_arg(args, int);
    uint8_t* id = va_arg(args, uint8_t*);
    int* hw = va_arg(args, int*);
    uint32_t* baudrate_default = va_arg(args, uint32_t*);
    bool* fd = va_arg(args, bool*);

    if (idx < 0 || idx >= (int)g_maby_tgtcfg.can_cnt) return MABY_ERR;

    const MABY_TGTCFG_CAN* can = &g_maby_tgtcfg.can[idx];

    if (id != NULL) *id = can->id;
    if (hw != NULL) *hw = can->hw;
    if (baudrate_default != NULL) *baudrate_default = can->baudrate_default;
    if (fd != NULL) *fd = can->fd;

    return MABY_OK;
}

MABY_RET maby_tgtcfg(MABY_TGTCFG_T flag, ...) {
    MABY_RET ret;
    va_list args;

    va_start(args, flag);

    switch (flag) {
        case MABY_TGTCFG_CAN_CNT: ret = tgtcfg_can_cnt(args); break;
        case MABY_TGTCFG_CAN_CFG: ret = tgtcfg_can_cfg(args); break;
        default:                  ret = MABY_ERR;             break;
    }

    va_end(args);

    return ret;
}
