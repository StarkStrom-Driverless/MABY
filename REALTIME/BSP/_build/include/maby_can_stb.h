#ifndef _MABY_CAN_STB_H_
#define _MABY_CAN_STB_H_

#include "maby_common.h"

typedef enum {
    MABY_CAN_STB_CAN0 = 0,
    MABY_CAN_STB_CAN1,
    MABY_CAN_STB_CAN2,
    MABY_CAN_STB_CAN3,
    MABY_CAN_STB_CAN4,
    MABY_CAN_STB_CAN5,
    MABY_CAN_STB_CAN6,
    MABY_CAN_STB_CAN7,
    MABY_CAN_STB_COUNT
} MABY_CAN_STB_T;

typedef struct MABY_CAN_STB_HDL MABY_CAN_STB_HDL;


MABY_CAN_STB_HDL* maby_can_stb_create(MABY_CAN_STB_T can);
MABY_RET maby_can_stb_free(MABY_CAN_STB_HDL* hdl);

MABY_RET maby_can_stb_activate(MABY_CAN_STB_HDL* hdl);
MABY_RET maby_can_stb_deactivate(MABY_CAN_STB_HDL* hdl);

#endif
