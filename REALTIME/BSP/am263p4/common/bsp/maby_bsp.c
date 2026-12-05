#include "maby_bsp.h"
#include "maby_boot_ll.h"

/* TODO: MCU+ SDK init (clocks, pinmux, interrupts, RTOS) */
MABY_RET maby_bsp_init(void) {
    return maby_boot_ll_init();
}

void maby_bsp_wait_exit(void) {
    for (;;) {
    }
}

void maby_bsp_halt(void) {
    for (;;) {
    }
}
