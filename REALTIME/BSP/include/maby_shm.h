#ifndef _MABY_SHM_H_
#define _MABY_SHM_H_

#include "maby_common.h"

#include <stdbool.h>
#include <stddef.h>

#define MABY_SHM_MAX_NAME_LEN 64

typedef struct {
    size_t len;
    uint32_t address;
    char* name;
    void* data;
    bool owner;
}MABY_SHM_HDL;

MABY_SHM_HDL* maby_shm_create(uint32_t address, size_t len);
MABY_SHM_HDL* maby_shm_open(uint32_t address, size_t len);
void* maby_shm_get(MABY_SHM_HDL* hdl);
MABY_RET maby_shm_destroy(MABY_SHM_HDL* hdl);

#endif
