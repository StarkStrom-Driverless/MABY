#ifndef _MABY_RING_H_
#define _MABY_RING_H_

#include "maby_common.h"

#include <stdatomic.h>

#define MABY_RING_DEPTH 1024u
#define MABY_RING_MASK (MABY_RING_DEPTH - 1u)

typedef struct {
    uint8_t data[MABY_RING_DEPTH];
    _Atomic uint32_t head;
    _Atomic uint32_t tail;
    _Atomic uint32_t failed;
}MABY_RING;

typedef enum {
    MABY_RING_SHM,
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

#endif
