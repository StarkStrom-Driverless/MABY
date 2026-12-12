#include "maby_tgtcfg_table.h"

static const MABY_TGTCFG_CAN tgtcfg_can[] = {
    {.id = 2, .hw = 4, .baudrate_default = 1000000u, .fd = true},
    {.id = 3, .hw = 5, .baudrate_default = 1000000u, .fd = true},
    {.id = 6, .hw = 3, .baudrate_default = 1000000u, .fd = true},
};

const MABY_TGTCFG_TABLE g_maby_tgtcfg = {
    .can_cnt = (uint8_t)(sizeof(tgtcfg_can) / sizeof(tgtcfg_can[0])),
    .can = tgtcfg_can,
};
