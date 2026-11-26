#ifndef _SHM_ORGA_H_
#define _SHM_ORGA_H_

#include "tgtsys_config.h"
#include "can_codec.h"
#include "eth_codec.h"
#include "maby_perf_mon.h"
#include "maby_ring.h"

#if MABY_CONFIG_DECODE(TGTSYS_CONFIG_CAN0) && !CAN_CODEC_CAN0_AVAILABLE
#error "can0: DECODE gesetzt, aber kein Code generiert (can.json)"
#endif
#if MABY_CONFIG_ENCODE(TGTSYS_CONFIG_CAN0) && !CAN_CODEC_CAN0_AVAILABLE
#error "can0: ENCODE gesetzt, aber kein Code generiert (can.json)"
#endif
#if MABY_CONFIG_DECODE(TGTSYS_CONFIG_CAN1) && !CAN_CODEC_CAN1_AVAILABLE
#error "can1: DECODE gesetzt, aber kein Code generiert (can.json)"
#endif
#if MABY_CONFIG_ENCODE(TGTSYS_CONFIG_CAN1) && !CAN_CODEC_CAN1_AVAILABLE
#error "can1: ENCODE gesetzt, aber kein Code generiert (can.json)"
#endif
#if MABY_CONFIG_DECODE(TGTSYS_CONFIG_CAN2) && !CAN_CODEC_CAN2_AVAILABLE
#error "can2: DECODE gesetzt, aber kein Code generiert (can.json)"
#endif
#if MABY_CONFIG_ENCODE(TGTSYS_CONFIG_CAN2) && !CAN_CODEC_CAN2_AVAILABLE
#error "can2: ENCODE gesetzt, aber kein Code generiert (can.json)"
#endif
#if MABY_CONFIG_DECODE(TGTSYS_CONFIG_CAN3) && !CAN_CODEC_CAN3_AVAILABLE
#error "can3: DECODE gesetzt, aber kein Code generiert (can.json)"
#endif
#if MABY_CONFIG_ENCODE(TGTSYS_CONFIG_CAN3) && !CAN_CODEC_CAN3_AVAILABLE
#error "can3: ENCODE gesetzt, aber kein Code generiert (can.json)"
#endif
#if MABY_CONFIG_DECODE(TGTSYS_CONFIG_CAN4) && !CAN_CODEC_CAN4_AVAILABLE
#error "can4: DECODE gesetzt, aber kein Code generiert (can.json)"
#endif
#if MABY_CONFIG_ENCODE(TGTSYS_CONFIG_CAN4) && !CAN_CODEC_CAN4_AVAILABLE
#error "can4: ENCODE gesetzt, aber kein Code generiert (can.json)"
#endif
#if MABY_CONFIG_DECODE(TGTSYS_CONFIG_CAN5) && !CAN_CODEC_CAN5_AVAILABLE
#error "can5: DECODE gesetzt, aber kein Code generiert (can.json)"
#endif
#if MABY_CONFIG_ENCODE(TGTSYS_CONFIG_CAN5) && !CAN_CODEC_CAN5_AVAILABLE
#error "can5: ENCODE gesetzt, aber kein Code generiert (can.json)"
#endif
#if MABY_CONFIG_DECODE(TGTSYS_CONFIG_CAN6) && !CAN_CODEC_CAN6_AVAILABLE
#error "can6: DECODE gesetzt, aber kein Code generiert (can.json)"
#endif
#if MABY_CONFIG_ENCODE(TGTSYS_CONFIG_CAN6) && !CAN_CODEC_CAN6_AVAILABLE
#error "can6: ENCODE gesetzt, aber kein Code generiert (can.json)"
#endif
#if MABY_CONFIG_DECODE(TGTSYS_CONFIG_CAN7) && !CAN_CODEC_CAN7_AVAILABLE
#error "can7: DECODE gesetzt, aber kein Code generiert (can.json)"
#endif
#if MABY_CONFIG_ENCODE(TGTSYS_CONFIG_CAN7) && !CAN_CODEC_CAN7_AVAILABLE
#error "can7: ENCODE gesetzt, aber kein Code generiert (can.json)"
#endif
#if MABY_CONFIG_DECODE(TGTSYS_CONFIG_UDP0) && !ETH_CODEC_UDP0_AVAILABLE
#error "udp0: DECODE gesetzt, aber kein Code generiert (eth.json)"
#endif
#if MABY_CONFIG_ENCODE(TGTSYS_CONFIG_UDP0) && !ETH_CODEC_UDP0_AVAILABLE
#error "udp0: ENCODE gesetzt, aber kein Code generiert (eth.json)"
#endif
#if MABY_CONFIG_DECODE(TGTSYS_CONFIG_UDP1) && !ETH_CODEC_UDP1_AVAILABLE
#error "udp1: DECODE gesetzt, aber kein Code generiert (eth.json)"
#endif
#if MABY_CONFIG_ENCODE(TGTSYS_CONFIG_UDP1) && !ETH_CODEC_UDP1_AVAILABLE
#error "udp1: ENCODE gesetzt, aber kein Code generiert (eth.json)"
#endif
#if MABY_CONFIG_DECODE(TGTSYS_CONFIG_UDP2) && !ETH_CODEC_UDP2_AVAILABLE
#error "udp2: DECODE gesetzt, aber kein Code generiert (eth.json)"
#endif
#if MABY_CONFIG_ENCODE(TGTSYS_CONFIG_UDP2) && !ETH_CODEC_UDP2_AVAILABLE
#error "udp2: ENCODE gesetzt, aber kein Code generiert (eth.json)"
#endif
#if MABY_CONFIG_DECODE(TGTSYS_CONFIG_UDP3) && !ETH_CODEC_UDP3_AVAILABLE
#error "udp3: DECODE gesetzt, aber kein Code generiert (eth.json)"
#endif
#if MABY_CONFIG_ENCODE(TGTSYS_CONFIG_UDP3) && !ETH_CODEC_UDP3_AVAILABLE
#error "udp3: ENCODE gesetzt, aber kein Code generiert (eth.json)"
#endif

typedef struct {
#if MABY_CONFIG_DECODE(TGTSYS_CONFIG_CAN0)
    struct can0_msgs_t can0;
#endif
#if MABY_CONFIG_DECODE(TGTSYS_CONFIG_CAN1)
    struct can1_msgs_t can1;
#endif
#if MABY_CONFIG_DECODE(TGTSYS_CONFIG_CAN2)
    struct can2_msgs_t can2;
#endif
#if MABY_CONFIG_DECODE(TGTSYS_CONFIG_CAN3)
    struct can3_msgs_t can3;
#endif
#if MABY_CONFIG_DECODE(TGTSYS_CONFIG_CAN4)
    struct can4_msgs_t can4;
#endif
#if MABY_CONFIG_DECODE(TGTSYS_CONFIG_CAN5)
    struct can5_msgs_t can5;
#endif
#if MABY_CONFIG_DECODE(TGTSYS_CONFIG_CAN6)
    struct can6_msgs_t can6;
#endif
#if MABY_CONFIG_DECODE(TGTSYS_CONFIG_CAN7)
    struct can7_msgs_t can7;
#endif
    uint8_t reserved;
}MABY_SHM_SIMULINK_CAN_RX;

typedef struct {
#if MABY_CONFIG_ENCODE(TGTSYS_CONFIG_CAN0)
    struct can0_tx_msgs_t can0;
#endif
#if MABY_CONFIG_ENCODE(TGTSYS_CONFIG_CAN1)
    struct can1_tx_msgs_t can1;
#endif
#if MABY_CONFIG_ENCODE(TGTSYS_CONFIG_CAN2)
    struct can2_tx_msgs_t can2;
#endif
#if MABY_CONFIG_ENCODE(TGTSYS_CONFIG_CAN3)
    struct can3_tx_msgs_t can3;
#endif
#if MABY_CONFIG_ENCODE(TGTSYS_CONFIG_CAN4)
    struct can4_tx_msgs_t can4;
#endif
#if MABY_CONFIG_ENCODE(TGTSYS_CONFIG_CAN5)
    struct can5_tx_msgs_t can5;
#endif
#if MABY_CONFIG_ENCODE(TGTSYS_CONFIG_CAN6)
    struct can6_tx_msgs_t can6;
#endif
#if MABY_CONFIG_ENCODE(TGTSYS_CONFIG_CAN7)
    struct can7_tx_msgs_t can7;
#endif
    uint8_t reserved;
}MABY_SHM_SIMULINK_CAN_TX;

typedef struct {
#if MABY_CONFIG_DECODE(TGTSYS_CONFIG_UDP0)
    struct udp0_msgs_t udp0;
#endif
#if MABY_CONFIG_DECODE(TGTSYS_CONFIG_UDP1)
    struct udp1_msgs_t udp1;
#endif
#if MABY_CONFIG_DECODE(TGTSYS_CONFIG_UDP2)
    struct udp2_msgs_t udp2;
#endif
#if MABY_CONFIG_DECODE(TGTSYS_CONFIG_UDP3)
    struct udp3_msgs_t udp3;
#endif
    uint8_t reserved;
}MABY_SHM_SIMULINK_ETH_RX;

typedef struct {
#if MABY_CONFIG_ENCODE(TGTSYS_CONFIG_UDP0)
    struct udp0_tx_msgs_t udp0;
#endif
#if MABY_CONFIG_ENCODE(TGTSYS_CONFIG_UDP1)
    struct udp1_tx_msgs_t udp1;
#endif
#if MABY_CONFIG_ENCODE(TGTSYS_CONFIG_UDP2)
    struct udp2_tx_msgs_t udp2;
#endif
#if MABY_CONFIG_ENCODE(TGTSYS_CONFIG_UDP3)
    struct udp3_tx_msgs_t udp3;
#endif
    uint8_t reserved;
}MABY_SHM_SIMULINK_ETH_TX;

typedef struct {
#if MABY_CONFIG_PASS(TGTSYS_CONFIG_CAN0)
    MABY_RING can0_rx;
    MABY_RING can0_tx;
#endif
#if MABY_CONFIG_PASS(TGTSYS_CONFIG_CAN1)
    MABY_RING can1_rx;
    MABY_RING can1_tx;
#endif
#if MABY_CONFIG_PASS(TGTSYS_CONFIG_CAN2)
    MABY_RING can2_rx;
    MABY_RING can2_tx;
#endif
#if MABY_CONFIG_PASS(TGTSYS_CONFIG_CAN3)
    MABY_RING can3_rx;
    MABY_RING can3_tx;
#endif
#if MABY_CONFIG_PASS(TGTSYS_CONFIG_CAN4)
    MABY_RING can4_rx;
    MABY_RING can4_tx;
#endif
#if MABY_CONFIG_PASS(TGTSYS_CONFIG_CAN5)
    MABY_RING can5_rx;
    MABY_RING can5_tx;
#endif
#if MABY_CONFIG_PASS(TGTSYS_CONFIG_CAN6)
    MABY_RING can6_rx;
    MABY_RING can6_tx;
#endif
#if MABY_CONFIG_PASS(TGTSYS_CONFIG_CAN7)
    MABY_RING can7_rx;
    MABY_RING can7_tx;
#endif
    uint8_t reserved;
}MABY_SHM_RING_CAN_TXRX;

typedef struct {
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
