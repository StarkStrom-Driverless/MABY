#ifndef _SHM_ORGA_H_
#define _SHM_ORGA_H_

#include "can_config.h"

typedef struct {
    struct maby_can_rx_msgs_t can_shm;
    struct maby_can_tx_msgs_t can_tx_shm;
}MABY_SHM_ORGA;

void shm_orga_set(MABY_SHM_ORGA* shm);
MABY_SHM_ORGA* shm_orga_get(void);

size_t shm_orga_get_size();

#endif