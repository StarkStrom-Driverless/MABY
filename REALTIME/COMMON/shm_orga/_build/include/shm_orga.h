#ifndef _SHM_ORGA_H_
#define _SHM_ORGA_H_

#include "tgtsys_config.h"
#include "can_codec.h"
#include "eth_codec.h"
#include "maby_perf_mon.h"
#include "maby_ring.h"

#define MABY_SHM_CAN_CHANNELS 8u
#define MABY_SHM_CAN_CFG_READY 0x4D414259u

typedef enum {
    MABY_SHM_CAN_TYPE_NONE = 0,
    MABY_SHM_CAN_TYPE_CAN,
    MABY_SHM_CAN_TYPE_CANFD
}MABY_SHM_CAN_TYPE;

typedef struct {
    uint32_t baudrate;
    uint8_t type;
    uint8_t decode;
    uint8_t encode;
    uint8_t pass;
}MABY_SHM_CAN_CFG_CH;

typedef struct {
    _Atomic uint32_t ready;
    MABY_SHM_CAN_CFG_CH ch[MABY_SHM_CAN_CHANNELS];
}MABY_SHM_CAN_CFG;

typedef struct can_rx_msgs_t MABY_SHM_SIMULINK_CAN_RX;
typedef struct can_tx_msgs_t MABY_SHM_SIMULINK_CAN_TX;

typedef struct eth_rx_msgs_t MABY_SHM_SIMULINK_ETH_RX;
typedef struct eth_tx_msgs_t MABY_SHM_SIMULINK_ETH_TX;

typedef struct {
    MABY_RING rx[MABY_SHM_CAN_CHANNELS];
    MABY_RING tx[MABY_SHM_CAN_CHANNELS];
}MABY_SHM_RING_CAN_TXRX;

typedef struct {
    MABY_SHM_CAN_CFG can_cfg;

    MABY_SHM_SIMULINK_CAN_TX simulink_can_tx;
    MABY_SHM_SIMULINK_CAN_RX simulink_can_rx;

    MABY_SHM_SIMULINK_ETH_TX simulink_eth_tx;
    MABY_SHM_SIMULINK_ETH_RX simulink_eth_rx;

    MABY_SHM_RING_CAN_TXRX raw_can_txrx;

    MABY_PERF_MON perf_mon;
}MABY_SHM_ORGA;

void shm_orga_set(MABY_SHM_ORGA* shm);
MABY_SHM_ORGA* shm_orga_get(void);

size_t shm_orga_get_size(void);


MABY_RING* shm_orga_get_ring_rx(MABY_SHM_ORGA* shm, uint8_t channel);
MABY_RING* shm_orga_get_ring_tx(MABY_SHM_ORGA* shm, uint8_t channel);

#endif
