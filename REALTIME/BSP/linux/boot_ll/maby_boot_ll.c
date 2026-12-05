#include "maby_boot_ll.h"

const MABY_BOOT_CFG g_maby_boot_cfg = { 0 };

MABY_RET maby_boot_ll_init(void) {
    return MABY_OK;
}

MABY_BOOT_SLOT maby_boot_ll_active_slot(void) {
    return MABY_BOOT_SLOT_A;
}

void maby_boot_ll_reset(void) {
}
