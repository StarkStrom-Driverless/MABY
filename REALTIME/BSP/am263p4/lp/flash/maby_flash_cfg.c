#include "maby_flash.h"

const MABY_FLASH_CFG g_maby_flash_cfg = {
    .flash_size   = 32u * 1024u * 1024u,
    .sector_size  = 4096u,
    .page_size    = 256u,
    .erase_opcode = 0x21u,
};
