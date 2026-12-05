#ifndef _MABY_BOOT_LL_H_
#define _MABY_BOOT_LL_H_

#include "maby_common_makros.h"

#include <stdint.h>

typedef enum {
    MABY_BOOT_SLOT_A,
    MABY_BOOT_SLOT_B
} MABY_BOOT_SLOT;

typedef struct {
    uint32_t bootinfo_offset;
    uint32_t bootinfo_size;
    uint32_t slot_a;
    uint32_t slot_b;
    uint32_t slot_size;
} MABY_BOOT_CFG;

extern const MABY_BOOT_CFG g_maby_boot_cfg;

MABY_RET maby_boot_ll_init(void);
MABY_BOOT_SLOT maby_boot_ll_active_slot(void);
void maby_boot_ll_reset(void);

#endif
