#ifndef _MABY_BOOT_H_
#define _MABY_BOOT_H_

#include "maby_boot_ll.h"
#include "maby_flash.h"

typedef struct MABY_BOOT_HDL MABY_BOOT_HDL;

MABY_BOOT_HDL* maby_boot_create(const MABY_BOOT_CFG* cfg, MABY_FLASH_HDL* flash);
MABY_RET maby_boot_free(MABY_BOOT_HDL* hdl);

MABY_BOOT_SLOT maby_boot_active_slot(const MABY_BOOT_HDL* hdl);
MABY_BOOT_SLOT maby_boot_update_slot(const MABY_BOOT_HDL* hdl);
uint32_t maby_boot_slot_size(const MABY_BOOT_HDL* hdl);

MABY_RET maby_boot_erase(MABY_BOOT_HDL* hdl, uint32_t offset, uint32_t len);
MABY_RET maby_boot_write(MABY_BOOT_HDL* hdl, uint32_t offset, const uint8_t* buf, uint32_t len);

MABY_RET maby_boot_activate(MABY_BOOT_HDL* hdl);
void maby_boot_reset(MABY_BOOT_HDL* hdl);

#endif
