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
    if (shm == NULL) return NULL;

    switch (channel) {
#if MABY_CONFIG_PASS(TGTSYS_CONFIG_CAN0)
        case 0: return &shm->raw_can_txrx.can0_rx;
#endif
#if MABY_CONFIG_PASS(TGTSYS_CONFIG_CAN1)
        case 1: return &shm->raw_can_txrx.can1_rx;
#endif
#if MABY_CONFIG_PASS(TGTSYS_CONFIG_CAN2)
        case 2: return &shm->raw_can_txrx.can2_rx;
#endif
#if MABY_CONFIG_PASS(TGTSYS_CONFIG_CAN3)
        case 3: return &shm->raw_can_txrx.can3_rx;
#endif
#if MABY_CONFIG_PASS(TGTSYS_CONFIG_CAN4)
        case 4: return &shm->raw_can_txrx.can4_rx;
#endif
#if MABY_CONFIG_PASS(TGTSYS_CONFIG_CAN5)
        case 5: return &shm->raw_can_txrx.can5_rx;
#endif
#if MABY_CONFIG_PASS(TGTSYS_CONFIG_CAN6)
        case 6: return &shm->raw_can_txrx.can6_rx;
#endif
#if MABY_CONFIG_PASS(TGTSYS_CONFIG_CAN7)
        case 7: return &shm->raw_can_txrx.can7_rx;
#endif
        default: return NULL;
    }
}

MABY_RING* shm_orga_get_ring_tx(MABY_SHM_ORGA* shm, uint8_t channel) {
    if (shm == NULL) return NULL;

    switch (channel) {
#if MABY_CONFIG_PASS(TGTSYS_CONFIG_CAN0)
        case 0: return &shm->raw_can_txrx.can0_tx;
#endif
#if MABY_CONFIG_PASS(TGTSYS_CONFIG_CAN1)
        case 1: return &shm->raw_can_txrx.can1_tx;
#endif
#if MABY_CONFIG_PASS(TGTSYS_CONFIG_CAN2)
        case 2: return &shm->raw_can_txrx.can2_tx;
#endif
#if MABY_CONFIG_PASS(TGTSYS_CONFIG_CAN3)
        case 3: return &shm->raw_can_txrx.can3_tx;
#endif
#if MABY_CONFIG_PASS(TGTSYS_CONFIG_CAN4)
        case 4: return &shm->raw_can_txrx.can4_tx;
#endif
#if MABY_CONFIG_PASS(TGTSYS_CONFIG_CAN5)
        case 5: return &shm->raw_can_txrx.can5_tx;
#endif
#if MABY_CONFIG_PASS(TGTSYS_CONFIG_CAN6)
        case 6: return &shm->raw_can_txrx.can6_tx;
#endif
#if MABY_CONFIG_PASS(TGTSYS_CONFIG_CAN7)
        case 7: return &shm->raw_can_txrx.can7_tx;
#endif
        default: return NULL;
    }
}
