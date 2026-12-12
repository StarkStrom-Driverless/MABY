#include "maby_tgtcfg_table.h"

static const MABY_TGTCFG_CAN tgtcfg_can[] = {
    {.id = 0, .hw = 0, .baudrate_default = 1000000u, .fd = true},
    {.id = 1, .hw = 1, .baudrate_default = 1000000u, .fd = true},
    {.id = 2, .hw = 2, .baudrate_default = 1000000u, .fd = true},
    {.id = 3, .hw = 3, .baudrate_default = 1000000u, .fd = true},
    {.id = 4, .hw = 4, .baudrate_default = 1000000u, .fd = true},
    {.id = 5, .hw = 5, .baudrate_default = 1000000u, .fd = true},
    {.id = 6, .hw = 6, .baudrate_default = 1000000u, .fd = true},
};

const MABY_TGTCFG_TABLE g_maby_tgtcfg = {
    .can_cnt = (uint8_t)(sizeof(tgtcfg_can) / sizeof(tgtcfg_can[0])),
    .can = tgtcfg_can,
};
