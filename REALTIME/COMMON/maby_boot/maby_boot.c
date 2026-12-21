#include "maby_boot.h"
#include "maby_mem.h"
#include "maby_print.h"

#include <stdbool.h>
#include <stddef.h>
#include <string.h>

#define MABY_BOOT_REGION_POS   128u
#define MABY_BOOT_VERIFY_CHUNK 64u

struct MABY_BOOT_HDL {
    MABY_BOOT_CFG cfg;
    MABY_FLASH_HDL* flash;
    MABY_BOOT_SLOT active;
    uint8_t* bootinfo;
};

static uint32_t slot_addr(const MABY_BOOT_HDL* hdl, MABY_BOOT_SLOT slot) {
    return (slot == MABY_BOOT_SLOT_B) ? hdl->cfg.slot_b : hdl->cfg.slot_a;
}

static bool range_ok(const MABY_BOOT_HDL* hdl, uint32_t offset, uint32_t len) {
    return offset <= hdl->cfg.slot_size && len <= hdl->cfg.slot_size - offset;
}

MABY_BOOT_HDL* maby_boot_create(const MABY_BOOT_CFG* cfg, MABY_FLASH_HDL* flash) {
    MABY_BOOT_HDL* hdl = NULL;

    if (cfg == NULL || flash == NULL) goto err_1;
    if (cfg->bootinfo_size < MABY_BOOT_REGION_POS + sizeof(uint32_t)) goto err_1;
    if (maby_boot_ll_init() != MABY_OK) goto err_1;

    hdl = maby_mem_calloc(sizeof(MABY_BOOT_HDL));
    if (hdl == NULL) goto err_1;

    hdl->bootinfo = maby_mem_calloc(cfg->bootinfo_size);
    if (hdl->bootinfo == NULL) goto err_2;

    hdl->cfg = *cfg;
    hdl->flash = flash;
    hdl->active = maby_boot_ll_active_slot();

    return hdl;

err_2:
    maby_mem_free(hdl);
err_1:
    return NULL;
}

MABY_RET maby_boot_free(MABY_BOOT_HDL* hdl) {
    if (hdl == NULL) return MABY_ERR;

    maby_mem_free(hdl->bootinfo);
    maby_mem_free(hdl);

    return MABY_OK;
}

MABY_BOOT_SLOT maby_boot_active_slot(const MABY_BOOT_HDL* hdl) {
    return (hdl != NULL) ? hdl->active : MABY_BOOT_SLOT_A;
}

MABY_BOOT_SLOT maby_boot_update_slot(const MABY_BOOT_HDL* hdl) {
    return (maby_boot_active_slot(hdl) == MABY_BOOT_SLOT_A) ? MABY_BOOT_SLOT_B : MABY_BOOT_SLOT_A;
}

uint32_t maby_boot_slot_size(const MABY_BOOT_HDL* hdl) {
    return (hdl != NULL) ? hdl->cfg.slot_size : 0u;
}

MABY_RET maby_boot_erase(MABY_BOOT_HDL* hdl, uint32_t offset, uint32_t len) {
    if (hdl == NULL || !range_ok(hdl, offset, len)) return MABY_ERR;

    return maby_flash_erase(hdl->flash, slot_addr(hdl, maby_boot_update_slot(hdl)) + offset, len);
}

MABY_RET maby_boot_write(MABY_BOOT_HDL* hdl, uint32_t offset, const uint8_t* buf, uint32_t len) {
    if (hdl == NULL || !range_ok(hdl, offset, len)) return MABY_ERR;

    return maby_flash_write(hdl->flash, slot_addr(hdl, maby_boot_update_slot(hdl)) + offset, buf, len);
}

MABY_RET maby_boot_activate(MABY_BOOT_HDL* hdl) {
    if (hdl == NULL) return MABY_ERR;

    const uint32_t addr = hdl->cfg.bootinfo_offset;
    const uint32_t size = hdl->cfg.bootinfo_size;
    const uint32_t region = (maby_boot_update_slot(hdl) == MABY_BOOT_SLOT_B) ? 1u : 0u;

    if (maby_flash_read(hdl->flash, addr, size, hdl->bootinfo) != MABY_OK) goto err;
    memcpy(&hdl->bootinfo[MABY_BOOT_REGION_POS], &region, sizeof(region));

    if (maby_flash_erase(hdl->flash, addr, size) != MABY_OK) goto err;
    if (maby_flash_write(hdl->flash, addr, hdl->bootinfo, size) != MABY_OK) goto err;

    for (uint32_t pos = 0u; pos < size; pos += MABY_BOOT_VERIFY_CHUNK) {
        uint8_t chunk[MABY_BOOT_VERIFY_CHUNK];
        uint32_t len = size - pos;
        if (len > MABY_BOOT_VERIFY_CHUNK) len = MABY_BOOT_VERIFY_CHUNK;

        if (maby_flash_read(hdl->flash, addr + pos, len, chunk) != MABY_OK) goto err;
        if (memcmp(chunk, &hdl->bootinfo[pos], len) != 0) goto err;
    }

    return MABY_OK;

err:
    MABY_PRINT(MABY_LOG_ERROR, "boot: bootinfo update failed");
    return MABY_ERR;
}

void maby_boot_reset(MABY_BOOT_HDL* hdl) {
    (void)hdl;

    maby_boot_ll_reset();
}
