#include "maby_boot_ll.h"

const MABY_BOOT_CFG g_maby_boot_cfg = {
    .bootinfo_offset = 0x80000u,
    .bootinfo_size   = 0x1000u,
    .slot_a          = 0x81000u,
    .slot_b          = 0x1081000u,
    .slot_size       = 0xF7F000u,
};
