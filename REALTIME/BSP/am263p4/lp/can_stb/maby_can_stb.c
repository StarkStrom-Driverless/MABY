#include "maby_can_stb.h"
#include "maby_mem.h"

#include "ti_drivers_config.h"
#include <board/ioexp/ioexp_tca6416.h>


#define MABY_CAN_STB_TCA6416_MCAN3_STB  10u
#define MABY_CAN_STB_TCA6416_BP_MUX_SEL 6u
#define MABY_CAN_STB_TCA6416_BP_MUX_EN  13u


typedef enum {
    MABY_CAN_STB_NONE,
    MABY_CAN_STB_TCA6416,
    MABY_CAN_STB_TCA6416_MUX
} MABY_CAN_STB_KIND;

struct MABY_CAN_STB_HDL {
    MABY_CAN_STB_T can;
    MABY_CAN_STB_KIND kind;
    uint32_t pin;
    TCA6416_Config ioexp;
};


#ifdef CONFIG_I2C_HLD_NUM_INSTANCES

static MABY_RET can_stb_tca6416_set(MABY_CAN_STB_HDL* hdl, uint32_t state) {
    if (TCA6416_setOutput(&hdl->ioexp, hdl->pin, state) != SystemP_SUCCESS) return MABY_ERR;
    if (TCA6416_config(&hdl->ioexp, hdl->pin, TCA6416_MODE_OUTPUT) != SystemP_SUCCESS) return MABY_ERR;

    return MABY_OK;
}

static MABY_RET can_stb_tca6416_open(MABY_CAN_STB_HDL* hdl, uint32_t pin) {
    TCA6416_Params params;
    TCA6416_Params_init(&params);

    hdl->kind = MABY_CAN_STB_TCA6416;
    hdl->pin = pin;

    if (TCA6416_open(&hdl->ioexp, &params) != SystemP_SUCCESS) return MABY_ERR;

    return MABY_OK;
}

static void can_stb_tca6416_close(MABY_CAN_STB_HDL* hdl) {
    TCA6416_close(&hdl->ioexp);
}

static MABY_RET can_stb_tca6416_pin_high(MABY_CAN_STB_HDL* hdl, uint32_t pin) {
    if (TCA6416_setOutput(&hdl->ioexp, pin, TCA6416_OUT_STATE_HIGH) != SystemP_SUCCESS) return MABY_ERR;
    if (TCA6416_config(&hdl->ioexp, pin, TCA6416_MODE_OUTPUT) != SystemP_SUCCESS) return MABY_ERR;

    return MABY_OK;
}

static MABY_RET can_stb_tca6416_bp_mux(MABY_CAN_STB_HDL* hdl) {
    TCA6416_Params params;
    TCA6416_Params_init(&params);

    if (TCA6416_open(&hdl->ioexp, &params) != SystemP_SUCCESS) return MABY_ERR;
    hdl->kind = MABY_CAN_STB_TCA6416_MUX;

    if (can_stb_tca6416_pin_high(hdl, MABY_CAN_STB_TCA6416_BP_MUX_SEL) != MABY_OK) return MABY_ERR;
    if (can_stb_tca6416_pin_high(hdl, MABY_CAN_STB_TCA6416_BP_MUX_EN) != MABY_OK) return MABY_ERR;

    return MABY_OK;
}

#else

static MABY_RET can_stb_tca6416_set(MABY_CAN_STB_HDL* hdl, uint32_t state) {
    (void)hdl;
    (void)state;
    return MABY_ERR;
}

static MABY_RET can_stb_tca6416_open(MABY_CAN_STB_HDL* hdl, uint32_t pin) {
    (void)hdl;
    (void)pin;
    return MABY_ERR;
}

static void can_stb_tca6416_close(MABY_CAN_STB_HDL* hdl) {
    (void)hdl;
}

static MABY_RET can_stb_tca6416_bp_mux(MABY_CAN_STB_HDL* hdl) {
    (void)hdl;
    return MABY_ERR;
}

#endif


MABY_CAN_STB_HDL* maby_can_stb_create(MABY_CAN_STB_T can) {
    MABY_CAN_STB_HDL* hdl = maby_mem_calloc(sizeof(MABY_CAN_STB_HDL));
    if (hdl == NULL) goto err_1;

    hdl->can = can;
    hdl->kind = MABY_CAN_STB_NONE;

    switch (can) {
        case MABY_CAN_STB_CAN0:
        case MABY_CAN_STB_CAN1:
        case MABY_CAN_STB_CAN2:
            break;

        case MABY_CAN_STB_CAN3:
            if (can_stb_tca6416_open(hdl, MABY_CAN_STB_TCA6416_MCAN3_STB) != MABY_OK) goto err_2;
            break;

        case MABY_CAN_STB_CAN5:
            if (can_stb_tca6416_bp_mux(hdl) != MABY_OK) goto err_3;
            break;

        case MABY_CAN_STB_CAN4:
        case MABY_CAN_STB_CAN6:
        case MABY_CAN_STB_CAN7:
            break;

        default:
            goto err_2;
    }

    return hdl;

err_3:
    if (hdl->kind != MABY_CAN_STB_NONE) can_stb_tca6416_close(hdl);
err_2:
    maby_mem_free(hdl);
err_1:
    return NULL;
}

MABY_RET maby_can_stb_free(MABY_CAN_STB_HDL* hdl) {
    if (hdl == NULL) return MABY_ERR;

    if (hdl->kind != MABY_CAN_STB_NONE) can_stb_tca6416_close(hdl);

    maby_mem_free(hdl);

    return MABY_OK;
}

MABY_RET maby_can_stb_activate(MABY_CAN_STB_HDL* hdl) {
    if (hdl == NULL) return MABY_ERR;

    switch (hdl->kind) {
        case MABY_CAN_STB_TCA6416: return can_stb_tca6416_set(hdl, TCA6416_OUT_STATE_HIGH);
        default:                   return MABY_OK;
    }
}

MABY_RET maby_can_stb_deactivate(MABY_CAN_STB_HDL* hdl) {
    if (hdl == NULL) return MABY_ERR;

    switch (hdl->kind) {
        case MABY_CAN_STB_TCA6416: return can_stb_tca6416_set(hdl, TCA6416_OUT_STATE_LOW);
        default:                   return MABY_OK;
    }
}
