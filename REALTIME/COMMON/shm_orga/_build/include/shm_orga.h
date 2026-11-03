#ifndef _SHM_ORGA_H_
#define _SHM_ORGA_H_

#include "can_config.h"
#include "maby_perf_mon.h"
#include "maby_ring.h"

typedef struct {
    struct maby_can_rx_msgs_t can_shm;
    struct maby_can_tx_msgs_t can_tx_shm;
    MABY_PERF_MON perf_mon;
    MABY_RING canfd_ring_rx;
    MABY_RING canfd_ring_tx;
}MABY_SHM_ORGA;

void shm_orga_set(MABY_SHM_ORGA* shm);
MABY_SHM_ORGA* shm_orga_get(void);

size_t shm_orga_get_size();

#endif