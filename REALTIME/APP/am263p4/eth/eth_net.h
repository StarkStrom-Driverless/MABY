#ifndef _ETH_NET_H_
#define _ETH_NET_H_

#include "maby_common.h"

typedef struct {
    uint8_t ip[4];
    uint8_t netmask[4];
    uint8_t gateway[4];
}ETH_NET_CFG;

MABY_RET eth_net_init(const ETH_NET_CFG* cfg);

#endif
