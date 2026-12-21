#ifndef _MABY_IPC_H_
#define _MABY_IPC_H_

#include "maby_common.h"

#include <stdbool.h>
#include <stdint.h>

#define MABY_IPC_SYNC_TIME 10u

typedef enum {
    MABY_IPC_MSG_NONE = 0,
    MABY_IPC_MSG_SYNC,
    MABY_IPC_MSG_UNSYNC,
    MABY_IPC_MSG_OK,
    MABY_IPC_MSG_CAN,
    MABY_IPC_MSG_CAN_RAW,
    MABY_IPC_MSG_ETH,

    MABY_IPC_MSG_COUNT
}MABY_IPC_OPCODE;

typedef struct {
    uint8_t opcode;
    uint8_t data;
}MABY_IPC_MSG;

static inline uint16_t maby_ipc_msg_pack(MABY_IPC_MSG msg) {
    return (uint16_t)(((uint16_t)msg.opcode << 8) | msg.data);
}

static inline MABY_IPC_MSG maby_ipc_msg_unpack(uint16_t raw) {
    MABY_IPC_MSG msg = { .opcode = (uint8_t)(raw >> 8), .data = (uint8_t)raw };
    return msg;
}

static inline bool maby_ipc_msg_valid(MABY_IPC_MSG msg) {
    return msg.opcode > MABY_IPC_MSG_NONE && msg.opcode < MABY_IPC_MSG_COUNT;
}

typedef enum {
    MABY_IPC_LINE_CORE0_CORE1 = 0,
    MABY_IPC_LINE_CORE0_CORE2,
    MABY_IPC_LINE_CORE0_CORE3,
    MABY_IPC_LINE_CORE1_CORE3,
    MABY_IPC_LINE_CORE1_CORE2,
    MABY_IPC_LINE_CORE2_CORE3
}MABY_IPC_LINE;

typedef enum {
    MABY_IPC_MASTER = 0,
    MABY_IPC_SLAVE
}MABY_IPC_MODE;


typedef struct MABY_IPC_HDL MABY_IPC_HDL;
typedef void (*MABY_IPC_UNSYNC_CB)(void* arg);

MABY_IPC_HDL* maby_ipc_create(MABY_IPC_LINE line, MABY_IPC_MODE mode);
MABY_RET maby_ipc_notify(MABY_IPC_HDL* hdl, MABY_IPC_OPCODE opcode, uint8_t data);
MABY_RET maby_ipc_wait(MABY_IPC_HDL* hdl, MABY_IPC_MSG* msg);
MABY_RET maby_ipc_free(MABY_IPC_HDL* hdl);
MABY_RET maby_ipc_sync(MABY_IPC_HDL* hdl);
MABY_RET maby_ipc_unsync(MABY_IPC_HDL* hdl);
MABY_RET maby_ipc_unsync_cb(MABY_IPC_HDL* hdl, MABY_IPC_UNSYNC_CB cb, void* arg);

#endif
