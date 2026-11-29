#include "maby_shm.h"
#include "maby_mem.h"

#include <string.h>

#define MABY_SHM_SIZE 0x40000u

static uint8_t g_maby_shm[MABY_SHM_SIZE] __attribute__((section(".bss.maby_shm"), aligned(64)));

struct MABY_SHM_HDL {
    uint32_t address;
    size_t len;
    void* data;
    bool owner;
};

static MABY_SHM_HDL* maby_shm_map(uint32_t address, size_t len, bool owner) {
    if (len == 0 || len > MABY_SHM_SIZE) goto err_1;

    MABY_SHM_HDL* hdl = maby_mem_calloc(sizeof(MABY_SHM_HDL));
    if (hdl == NULL) goto err_1;

    hdl->address = address;
    hdl->len = len;
    hdl->data = g_maby_shm;
    hdl->owner = owner;

    if (owner) memset(hdl->data, 0, len);

    return hdl;

err_1:
    return NULL;
}

MABY_SHM_HDL* maby_shm_create(uint32_t address, size_t len) {
    return maby_shm_map(address, len, true);
}

MABY_SHM_HDL* maby_shm_open(uint32_t address, size_t len) {
    return maby_shm_map(address, len, false);
}

void* maby_shm_get(MABY_SHM_HDL* hdl) {
    if (hdl == NULL) return NULL;

    return hdl->data;
}

MABY_RET maby_shm_destroy(MABY_SHM_HDL* hdl) {
    if (hdl == NULL) return MABY_ERR;

    maby_mem_free(hdl);

    return MABY_OK;
}
