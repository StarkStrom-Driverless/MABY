#include "maby_bsp.h"

/* TODO: MCU+ SDK init (clocks, pinmux, interrupts, RTOS) */
MABY_RET maby_bsp_init(void) {
    return MABY_OK;
}

void maby_bsp_wait_exit(void) {
    for (;;) {
    }
}

void maby_bsp_halt(void) {
    for (;;) {
    }
}
