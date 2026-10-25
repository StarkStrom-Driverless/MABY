#ifndef _SHM_ORGA_H_
#define _SHM_ORGA_H_

#include "can_config.h"

typedef struct {
    struct maby_can_msgs_t can_shm;
}MABY_SHM_ORGA;

size_t shm_orga_get_size();

#endif