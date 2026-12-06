#include "maby_flash.h"
#include "maby_mem.h"
#include "maby_print.h"

#include <board/flash.h>
#include <drivers/soc.h>
#include <drivers/hw_include/cslr_soc.h>
#include <drivers/hw_include/hw_types.h>
#include <kernel/dpl/SystemP.h>

#include <stdbool.h>
#include <string.h>

#define MABY_FLASH_FSS_BOOT_CONFIG_MASK 0x840u
#define MABY_FLASH_FSS_BOOT_CONFIG_SEG  0x844u

struct MABY_FLASH_HDL {
    Flash_Handle flash;
    const Flash_Attrs* attrs;
    uint32_t mask;
    uint32_t seg;
    uint8_t* page;
};

__attribute__((weak)) Flash_Config gFlashConfig[1];
__attribute__((weak)) uint32_t gFlashConfigNum = 0u;
__attribute__((weak)) Flash_Handle gFlashHandle[1];

static MABY_FLASH_HDL* g_flash = NULL;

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
    return addr <= hdl->attrs->flashSize && len <= hdl->attrs->flashSize - addr;
}

MABY_FLASH_HDL* maby_flash_create(uint32_t instance) {
    MABY_FLASH_HDL* hdl = NULL;

    if (g_flash != NULL) goto err_1;

    if (instance >= gFlashConfigNum || gFlashHandle[instance] == NULL) {
        MABY_PRINT(MABY_LOG_ERROR, "flash: instance %u not configured or not open", (unsigned)instance);
        goto err_1;
    }

    hdl = maby_mem_calloc(sizeof(MABY_FLASH_HDL));
    if (hdl == NULL) goto err_1;

    hdl->flash = gFlashHandle[instance];
    hdl->attrs = Flash_getAttrs(instance);
    if (hdl->attrs == NULL) goto err_2;

    hdl->page = maby_mem_calloc(hdl->attrs->pageSize);
    if (hdl->page == NULL) goto err_2;

    hdl->mask = fss_read(MABY_FLASH_FSS_BOOT_CONFIG_MASK);
    hdl->seg = fss_read(MABY_FLASH_FSS_BOOT_CONFIG_SEG);

    g_flash = hdl;
    return hdl;

err_2:
    maby_mem_free(hdl);
err_1:
    return NULL;
}

MABY_RET maby_flash_free(MABY_FLASH_HDL* hdl) {
    if (hdl == NULL) return MABY_ERR;

    g_flash = NULL;
    maby_mem_free(hdl->page);
    maby_mem_free(hdl);

    return MABY_OK;
}

MABY_RET maby_flash_read(MABY_FLASH_HDL* hdl, uint32_t addr, uint32_t len, uint8_t* buf) {
    if (hdl == NULL || buf == NULL || !range_ok(hdl, addr, len)) return MABY_ERR;

    remap_off();
    int32_t status = Flash_read(hdl->flash, addr, buf, len);
    remap_on(hdl);

    if (status != SystemP_SUCCESS) {
        MABY_PRINT(MABY_LOG_ERROR, "flash: read 0x%08x len 0x%x failed, status %d", (unsigned)addr, (unsigned)len, (int)status);
        return MABY_ERR;
    }

    return MABY_OK;
}

MABY_RET maby_flash_erase(MABY_FLASH_HDL* hdl, uint32_t addr, uint32_t len) {
    if (hdl == NULL) return MABY_ERR;

    const uint32_t sector = hdl->attrs->sectorSize;
    if ((addr % sector) != 0u) return MABY_ERR;
    len = ((len + sector - 1u) / sector) * sector;
    if (!range_ok(hdl, addr, len)) return MABY_ERR;

    MABY_RET ret = MABY_OK;

    remap_off();
    for (uint32_t pos = 0u; pos < len; pos += sector) {
        uint32_t sector_num = 0u;
        uint32_t page_num = 0u;
        int32_t status = Flash_offsetToSectorPage(hdl->flash, addr + pos, &sector_num, &page_num);
        if (status == SystemP_SUCCESS) status = Flash_eraseSector(hdl->flash, sector_num);
        if (status != SystemP_SUCCESS) {
            MABY_PRINT(MABY_LOG_ERROR, "flash: erase sector 0x%08x failed, status %d", (unsigned)(addr + pos), (int)status);
            ret = MABY_ERR;
            break;
        }
    }
    remap_on(hdl);

    return ret;
}

MABY_RET maby_flash_write(MABY_FLASH_HDL* hdl, uint32_t addr, const uint8_t* buf, uint32_t len) {
    if (hdl == NULL || buf == NULL || !range_ok(hdl, addr, len)) return MABY_ERR;

    const uint32_t page = hdl->attrs->pageSize;
    MABY_RET ret = MABY_OK;

    while (len > 0u) {
        uint32_t page_addr = addr - (addr % page);
        uint32_t pos = addr - page_addr;
        uint32_t n = page - pos;
        if (n > len) n = len;

        memset(hdl->page, 0xFF, page);
        memcpy(&hdl->page[pos], buf, n);

        remap_off();
        int32_t status = Flash_write(hdl->flash, page_addr, hdl->page, page);
        remap_on(hdl);

        if (status != SystemP_SUCCESS) {
            MABY_PRINT(MABY_LOG_ERROR, "flash: write page 0x%08x failed, status %d", (unsigned)page_addr, (int)status);
            ret = MABY_ERR;
            break;
        }

        addr += n;
        buf += n;
        len -= n;
    }

    return ret;
}
