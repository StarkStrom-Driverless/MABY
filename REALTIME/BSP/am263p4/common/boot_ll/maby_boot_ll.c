#include "maby_boot_ll.h"

#include <drivers/soc.h>
#include <drivers/hw_include/cslr_soc.h>
#include <drivers/hw_include/hw_types.h>

#define MABY_BOOT_LL_FSS_BOOT_CONFIG_SEG 0x844u

static MABY_BOOT_SLOT g_active = MABY_BOOT_SLOT_A;

MABY_RET maby_boot_ll_init(void) {
    g_active = (HW_RD_REG32(CSL_MSS_CTRL_U_BASE + MABY_BOOT_LL_FSS_BOOT_CONFIG_SEG) != 0u) ? MABY_BOOT_SLOT_B
                                                                                          : MABY_BOOT_SLOT_A;
    return MABY_OK;
}

MABY_BOOT_SLOT maby_boot_ll_active_slot(void) {
    return g_active;
}

void maby_boot_ll_reset(void) {
    SOC_generateSwWarmReset();
    for (;;) {
    }
}
