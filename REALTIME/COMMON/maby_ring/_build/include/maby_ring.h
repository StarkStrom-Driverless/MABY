#ifndef _MABY_RING_H_
#define _MABY_RING_H_

#include "maby_common.h"

#include <stdatomic.h>
#include <stdbool.h>

#define MABY_RING_DEPTH 4096u
#define MABY_RING_MASK (MABY_RING_DEPTH - 1u)

typedef struct {
    uint8_t data[MABY_RING_DEPTH];
    _Atomic uint32_t head;
    _Atomic uint32_t tail;
    _Atomic uint32_t failed;
    _Atomic uint32_t notify;
}MABY_RING;

typedef enum {
    MABY_RING_SHM_CH0,
    MABY_RING_SHM_CH1,
    MABY_RING_SHM_CH2,
    MABY_RING_SHM_CH3,
    MABY_RING_SHM_CH4,
    MABY_RING_SHM_CH5,
    MABY_RING_SHM_CH6,
    MABY_RING_SHM_CH7,
    MABY_RING_LOCAL
}MABY_RING_TPYE;

typedef enum {
    MABY_RING_HOST_MODEL,
    MABY_RING_HOST_CAN
}MABY_RING_HOST;

typedef struct {
    MABY_RING* push_ring;
    MABY_RING* pop_ring;
    MABY_RING_TPYE type;
    MABY_RING_HOST host;
}MABY_RING_HDL;


MABY_RING_HDL* maby_ring_create(MABY_RING_TPYE type, MABY_RING_HOST host);
MABY_RET maby_ring_free(MABY_RING_HDL* hdl);
MABY_RET maby_ring_copy_pop(MABY_RING_HDL* hdl, uint8_t* data, uint32_t len);
MABY_RET maby_ring_copy_push(MABY_RING_HDL* hdl, uint8_t* data, uint32_t len);
MABY_RET maby_ring_get_used(MABY_RING_HDL* hdl, uint32_t* used);
bool maby_ring_push_notify_request(MABY_RING_HDL* hdl);
void maby_ring_push_notify_cancel(MABY_RING_HDL* hdl);
void maby_ring_pop_notify_clear(MABY_RING_HDL* hdl);

#endif
