#include "shm_orga.h"

#include <stddef.h>

size_t shm_orga_get_size(void) {
    return sizeof(MABY_SHM_ORGA);
}

static MABY_SHM_ORGA* g_shm_orga = NULL;

void shm_orga_set(MABY_SHM_ORGA* shm) {
    g_shm_orga = shm;
}

MABY_SHM_ORGA* shm_orga_get(void) {
    return g_shm_orga;
}

MABY_RING* shm_orga_get_ring_rx(MABY_SHM_ORGA* shm, uint8_t channel) {
    if (shm == NULL || channel >= MABY_SHM_CAN_CHANNELS) return NULL;

    return &shm->raw_can_txrx.rx[channel];
}

MABY_RING* shm_orga_get_ring_tx(MABY_SHM_ORGA* shm, uint8_t channel) {
    if (shm == NULL || channel >= MABY_SHM_CAN_CHANNELS) return NULL;

    return &shm->raw_can_txrx.tx[channel];
}
