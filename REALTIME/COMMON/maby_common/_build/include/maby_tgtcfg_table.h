#ifndef _MABY_TGTCFG_TABLE_H_
#define _MABY_TGTCFG_TABLE_H_

#include "maby_common_makros.h"

typedef struct {
    uint8_t id;
    int hw;
    uint32_t baudrate_default;
    bool fd;
} MABY_TGTCFG_CAN;

typedef struct {
    uint8_t can_cnt;
    const MABY_TGTCFG_CAN* can;
} MABY_TGTCFG_TABLE;

extern const MABY_TGTCFG_TABLE g_maby_tgtcfg;

#endif
