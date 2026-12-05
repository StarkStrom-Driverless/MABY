#ifndef _MABY_FLASH_H_
#define _MABY_FLASH_H_

#include "maby_common_makros.h"

#include <stdint.h>

typedef struct {
    uint32_t flash_size;
    uint32_t sector_size;
    uint32_t page_size;
    uint8_t erase_opcode;
} MABY_FLASH_CFG;

typedef struct MABY_FLASH_HDL MABY_FLASH_HDL;

extern const MABY_FLASH_CFG g_maby_flash_cfg;

MABY_FLASH_HDL* maby_flash_create(const MABY_FLASH_CFG* cfg);
MABY_RET maby_flash_free(MABY_FLASH_HDL* hdl);

MABY_RET maby_flash_read(MABY_FLASH_HDL* hdl, uint32_t addr, uint32_t len, uint8_t* buf);
MABY_RET maby_flash_erase(MABY_FLASH_HDL* hdl, uint32_t addr, uint32_t len);
MABY_RET maby_flash_write(MABY_FLASH_HDL* hdl, uint32_t addr, const uint8_t* buf, uint32_t len);

#endif
