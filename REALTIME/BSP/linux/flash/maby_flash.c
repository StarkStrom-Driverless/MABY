#include "maby_flash.h"
#include "maby_print.h"

#include <stddef.h>

MABY_FLASH_HDL* maby_flash_create(uint32_t instance) {
    (void)instance;
    MABY_PRINT(MABY_LOG_ERROR, "flash not supported on linux");
    return NULL;
}

MABY_RET maby_flash_free(MABY_FLASH_HDL* hdl) {
    (void)hdl;
    return MABY_ERR;
}

MABY_RET maby_flash_read(MABY_FLASH_HDL* hdl, uint32_t addr, uint32_t len, uint8_t* buf) {
    (void)hdl;
    (void)addr;
    (void)len;
    (void)buf;
    return MABY_ERR;
}

MABY_RET maby_flash_erase(MABY_FLASH_HDL* hdl, uint32_t addr, uint32_t len) {
    (void)hdl;
    (void)addr;
    (void)len;
    return MABY_ERR;
}

MABY_RET maby_flash_write(MABY_FLASH_HDL* hdl, uint32_t addr, const uint8_t* buf, uint32_t len) {
    (void)hdl;
    (void)addr;
    (void)buf;
    (void)len;
    return MABY_ERR;
}
