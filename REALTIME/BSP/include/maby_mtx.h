#ifndef _MABY_MTX_H_
#define _MABY_MTX_H_

#include "maby_common.h"

typedef struct MABY_MTX_HDL MABY_MTX_HDL;

MABY_MTX_HDL* maby_mtx_create(void);
MABY_RET maby_mtx_free(MABY_MTX_HDL* hdl);

MABY_RET maby_mtx_lock(MABY_MTX_HDL* hdl);
MABY_RET maby_mtx_unlock(MABY_MTX_HDL* hdl);
MABY_RET maby_mtx_trylock(MABY_MTX_HDL* hdl);

#endif