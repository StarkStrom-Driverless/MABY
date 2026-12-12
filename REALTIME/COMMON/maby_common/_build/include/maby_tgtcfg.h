#ifndef _MABY_TGTCFG_H_
#define _MABY_TGTCFG_H_

#include "maby_common_makros.h"

typedef enum {
    MABY_TGTCFG_CAN_CNT,
    MABY_TGTCFG_CAN_CFG,
} MABY_TGTCFG_T;

MABY_RET maby_tgtcfg(MABY_TGTCFG_T flag, ...);

#endif
