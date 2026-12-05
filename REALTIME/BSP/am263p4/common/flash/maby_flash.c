#include "maby_flash.h"
#include "maby_mem.h"
#include "maby_print.h"

#include <drivers/flsopskd.h>
#include <drivers/soc.h>
#include <drivers/hw_include/cslr_soc.h>
#include <drivers/hw_include/hw_types.h>
#include <kernel/dpl/ClockP.h>
#include <kernel/dpl/SystemP.h>

#include <stdbool.h>
#include <string.h>

#define MABY_FLASH_FSS_BOOT_CONFIG_MASK 0x840u
#define MABY_FLASH_FSS_BOOT_CONFIG_SEG  0x844u
#define MABY_FLASH_POLL_TIMEOUT_US      2000000u

struct MABY_FLASH_HDL {
    MABY_FLASH_CFG cfg;
    FLSOPSKD_Handle flsopskd;
    uint32_t mask;
    uint32_t seg;
    uint8_t* page;
};

static MABY_FLASH_HDL* g_flash = NULL;

uint32_t FLSOPSKD_usrGetTicks(void) {
    return ClockP_getTicks();
}

static uint32_t fss_read(uint32_t reg) {
    return HW_RD_REG32(CSL_MSS_CTRL_U_BASE + reg);
}

static void fss_write(uint32_t mask, uint32_t seg) {
    SOC_controlModuleUnlockMMR(SOC_DOMAIN_ID_MAIN, MSS_CTRL_PARTITION0);
    HW_WR_REG32(CSL_MSS_CTRL_U_BASE + MABY_FLASH_FSS_BOOT_CONFIG_MASK, mask);
    HW_WR_REG32(CSL_MSS_CTRL_U_BASE + MABY_FLASH_FSS_BOOT_CONFIG_SEG, seg);
    SOC_controlModuleLockMMR(SOC_DOMAIN_ID_MAIN, MSS_CTRL_PARTITION0);
}

static void remap_off(void) {
    fss_write(0u, 0u);
}

static void remap_on(const MABY_FLASH_HDL* hdl) {
    fss_write(hdl->mask, hdl->seg);
}

static bool range_ok(const MABY_FLASH_HDL* hdl, uint32_t addr, uint32_t len) {
    return addr <= hdl->cfg.flash_size && len <= hdl->cfg.flash_size - addr;
}

MABY_FLASH_HDL* maby_flash_create(const MABY_FLASH_CFG* cfg) {
    MABY_FLASH_HDL* hdl = NULL;

    if (cfg == NULL || g_flash != NULL) goto err_1;

    hdl = maby_mem_calloc(sizeof(MABY_FLASH_HDL));
    if (hdl == NULL) goto err_1;

    hdl->cfg = *cfg;

    hdl->page = maby_mem_calloc(cfg->page_size);
    if (hdl->page == NULL) goto err_2;

    FLSOPSKD_Params params;
    FLSOPSKD_Params_init(&params);
    params.eraseOpCode      = cfg->erase_opcode;
    params.eraseExOpCode    = cfg->erase_opcode;
    params.pageSizeInBytes  = (uint16_t)cfg->page_size;
    params.eraseSizeInBytes = cfg->sector_size;
    params.pollTimeout      = ClockP_usecToTicks(MABY_FLASH_POLL_TIMEOUT_US);

    if (FLSOPSKD_init(&hdl->flsopskd, &params) != SystemP_SUCCESS) {
        MABY_PRINT(MABY_LOG_ERROR, "flash: FLSOPSKD_init failed");
        goto err_3;
    }

    hdl->mask = fss_read(MABY_FLASH_FSS_BOOT_CONFIG_MASK);
    hdl->seg = fss_read(MABY_FLASH_FSS_BOOT_CONFIG_SEG);

    g_flash = hdl;
    return hdl;

err_3:
    maby_mem_free(hdl->page);
err_2:
    maby_mem_free(hdl);
err_1:
    return NULL;
}

MABY_RET maby_flash_free(MABY_FLASH_HDL* hdl) {
    if (hdl == NULL) return MABY_ERR;

    FLSOPSKD_deinit(&hdl->flsopskd);

    g_flash = NULL;
    maby_mem_free(hdl->page);
    maby_mem_free(hdl);

    return MABY_OK;
}

MABY_RET maby_flash_read(MABY_FLASH_HDL* hdl, uint32_t addr, uint32_t len, uint8_t* buf) {
    if (hdl == NULL || buf == NULL || !range_ok(hdl, addr, len)) return MABY_ERR;

    remap_off();
    memcpy(buf, (const void*)(uintptr_t)(SOC_getFlashDataBaseAddr() + addr), len);
    remap_on(hdl);

    return MABY_OK;
}

MABY_RET maby_flash_erase(MABY_FLASH_HDL* hdl, uint32_t addr, uint32_t len) {
    if (hdl == NULL) return MABY_ERR;

    const uint32_t sector = hdl->cfg.sector_size;
    if ((addr % sector) != 0u) return MABY_ERR;
    len = ((len + sector - 1u) / sector) * sector;
    if (!range_ok(hdl, addr, len)) return MABY_ERR;

    MABY_RET ret = MABY_OK;

    remap_off();
    for (uint32_t pos = 0u; pos < len; pos += sector) {
        if (FLSOPSKD_erase(&hdl->flsopskd, addr + pos) != SystemP_SUCCESS) {
            ret = MABY_ERR;
            break;
        }
    }
    remap_on(hdl);

    return ret;
}

MABY_RET maby_flash_write(MABY_FLASH_HDL* hdl, uint32_t addr, const uint8_t* buf, uint32_t len) {
    if (hdl == NULL || buf == NULL || !range_ok(hdl, addr, len)) return MABY_ERR;

    const uint32_t page = hdl->cfg.page_size;
    MABY_RET ret = MABY_OK;

    remap_off();
    while (len > 0u) {
        uint32_t page_addr = addr - (addr % page);
        uint32_t pos = addr - page_addr;
        uint32_t n = page - pos;
        if (n > len) n = len;

        memset(hdl->page, 0xFF, page);
        memcpy(&hdl->page[pos], buf, n);
        if (FLSOPSKD_write(&hdl->flsopskd, page_addr, hdl->page, page) != SystemP_SUCCESS) {
            ret = MABY_ERR;
            break;
        }

        addr += n;
        buf += n;
        len -= n;
    }
    remap_on(hdl);

    return ret;
}
