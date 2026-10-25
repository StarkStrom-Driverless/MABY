#include "shm_orga.h"

size_t shm_orga_get_size() {
    return sizeof(MABY_SHM_ORGA);
}

static MABY_SHM_ORGA* g_shm_orga = NULL;

void shm_orga_set(MABY_SHM_ORGA* shm) {
    g_shm_orga = shm;
}

MABY_SHM_ORGA* shm_orga_get(void) {
    return g_shm_orga;
}
