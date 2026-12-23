#include "maby_can_stb.h"
#include "maby_common_makros.h"
#include "maby_mem.h"

#include "ti_drivers_config.h"
#include <stdbool.h>
#include <drivers/gpio.h>
#include <board/ioexp/ioexp_tca6416.h>


/* IO-Expander auf dem LaunchPad */
#define MABY_CAN_STB_TCA6416_BP_MUX_SEL  6u    /* low:  ADC und LIN2 (STB) auf den BoosterPack */
#define MABY_CAN_STB_TCA6416_PRU_MUX_SEL 7u    /* high: PRU0-Pins auf den BoosterPack statt auf Ethernet-PHY 2 */
#define MABY_CAN_STB_TCA6416_MUX_EN      13u


struct MABY_CAN_STB_HDL {
    MABY_CAN_STB_T can;
    bool running;
};


/* can_stb wird fuer alle Kerne uebersetzt, I2C und die STB-Pins hat nur der CAN-Kern */
#ifdef CONFIG_I2C_HLD_NUM_INSTANCES

/* STB_VEHICLE haengt gemeinsam an den Transceivern CAN1 bis CAN5 */
static uint32_t g_vehicle_running = 0u;
static bool g_mux_ready = false;

static MABY_RET can_stb_mux_pin(TCA6416_Config* ioexp, uint32_t pin, uint32_t state) {
    if (TCA6416_setOutput(ioexp, pin, state) != SystemP_SUCCESS) return MABY_ERR;
    if (TCA6416_config(ioexp, pin, TCA6416_MODE_OUTPUT) != SystemP_SUCCESS) return MABY_ERR;

    return MABY_OK;
}

static MABY_RET can_stb_mux_init(void) {
    static TCA6416_Config ioexp;
    TCA6416_Params params;
    TCA6416_Params_init(&params);

    if (g_mux_ready) return MABY_OK;
    if (TCA6416_open(&ioexp, &params) != SystemP_SUCCESS) return MABY_ERR;

    MABY_RET ret = can_stb_mux_pin(&ioexp, MABY_CAN_STB_TCA6416_BP_MUX_SEL, TCA6416_OUT_STATE_LOW);
    if (ret == MABY_OK) ret = can_stb_mux_pin(&ioexp, MABY_CAN_STB_TCA6416_PRU_MUX_SEL, TCA6416_OUT_STATE_HIGH);
    if (ret == MABY_OK) ret = can_stb_mux_pin(&ioexp, MABY_CAN_STB_TCA6416_MUX_EN, TCA6416_OUT_STATE_HIGH);

    TCA6416_close(&ioexp);
    g_mux_ready = (ret == MABY_OK);

    return ret;
}

static MABY_RET can_stb_open(MABY_CAN_STB_HDL* hdl) {
    /* CAN laeuft auch ohne Mux (STB hat Pull-down), nur die IOs fehlen dann */
    if (can_stb_mux_init() != MABY_OK) MABY_PRINT(MABY_LOG_ERROR, "LaunchPad mux init failed, IOs not routed");

    if (hdl->can == MABY_CAN_STB_CAN4) GPIO_pinWriteHigh(CONFIG_CAN6_TERM_EN_BASE_ADDR, CONFIG_CAN6_TERM_EN_PIN);

    return MABY_OK;
}

static MABY_RET can_stb_set(MABY_CAN_STB_HDL* hdl, bool running) {
    if (hdl->can == MABY_CAN_STB_CAN4) {
        if (running) GPIO_pinWriteLow(CONFIG_CAN_STB_XCP_BASE_ADDR, CONFIG_CAN_STB_XCP_PIN);
        else         GPIO_pinWriteHigh(CONFIG_CAN_STB_XCP_BASE_ADDR, CONFIG_CAN_STB_XCP_PIN);
        hdl->running = running;
        return MABY_OK;
    }

    if (running && !hdl->running) g_vehicle_running++;
    if (!running && hdl->running) g_vehicle_running--;
    hdl->running = running;

    if (g_vehicle_running > 0u) GPIO_pinWriteLow(CONFIG_CAN_STB_VEHICLE_BASE_ADDR, CONFIG_CAN_STB_VEHICLE_PIN);
    else                        GPIO_pinWriteHigh(CONFIG_CAN_STB_VEHICLE_BASE_ADDR, CONFIG_CAN_STB_VEHICLE_PIN);

    return MABY_OK;
}

#else

static MABY_RET can_stb_open(MABY_CAN_STB_HDL* hdl) {
    (void)hdl;
    return MABY_ERR;
}

static MABY_RET can_stb_set(MABY_CAN_STB_HDL* hdl, bool running) {
    (void)hdl;
    (void)running;
    return MABY_ERR;
}

#endif


MABY_CAN_STB_HDL* maby_can_stb_create(MABY_CAN_STB_T can) {
    switch (can) {
        case MABY_CAN_STB_CAN4:
        case MABY_CAN_STB_CAN6:
        case MABY_CAN_STB_CAN7:
            break;
        default:
            return NULL;
    }

    MABY_CAN_STB_HDL* hdl = maby_mem_calloc(sizeof(MABY_CAN_STB_HDL));
    if (hdl == NULL) return NULL;

    hdl->can = can;
    hdl->running = false;

    if (can_stb_open(hdl) != MABY_OK) {
        maby_mem_free(hdl);
        return NULL;
    }

    return hdl;
}

MABY_RET maby_can_stb_free(MABY_CAN_STB_HDL* hdl) {
    if (hdl == NULL) return MABY_ERR;

    if (hdl->running) (void)can_stb_set(hdl, false);

    maby_mem_free(hdl);

    return MABY_OK;
}

MABY_RET maby_can_stb_activate(MABY_CAN_STB_HDL* hdl) {
    if (hdl == NULL) return MABY_ERR;

    return can_stb_set(hdl, false);
}

MABY_RET maby_can_stb_deactivate(MABY_CAN_STB_HDL* hdl) {
    if (hdl == NULL) return MABY_ERR;

    return can_stb_set(hdl, true);
}
