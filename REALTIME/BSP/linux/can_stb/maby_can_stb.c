#include "maby_can_stb.h"
#include "maby_mem.h"


struct MABY_CAN_STB_HDL {
    MABY_CAN_STB_T can;
};


MABY_CAN_STB_HDL* maby_can_stb_create(MABY_CAN_STB_T can) {
    if (can >= MABY_CAN_STB_COUNT) return NULL;

    MABY_CAN_STB_HDL* hdl = maby_mem_calloc(sizeof(MABY_CAN_STB_HDL));
    if (hdl == NULL) return NULL;

    hdl->can = can;

    return hdl;
}

MABY_RET maby_can_stb_free(MABY_CAN_STB_HDL* hdl) {
    if (hdl == NULL) return MABY_ERR;

    maby_mem_free(hdl);

    return MABY_OK;
}

MABY_RET maby_can_stb_activate(MABY_CAN_STB_HDL* hdl) {
    if (hdl == NULL) return MABY_ERR;

    return MABY_OK;
}

MABY_RET maby_can_stb_deactivate(MABY_CAN_STB_HDL* hdl) {
    if (hdl == NULL) return MABY_ERR;

    return MABY_OK;
}
