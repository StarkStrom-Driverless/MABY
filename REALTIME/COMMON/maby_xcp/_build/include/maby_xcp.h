#ifndef _MABY_XCP_H_
#define _MABY_XCP_H_

#include "maby_common.h"
#include "maby_canfd.h"

#define MABY_XCP_CRO_ID         0x7E0u
#define MABY_XCP_DTO_ID         0x7E1u
#define MABY_XCP_TASK_PRIO      1
#define MABY_XCP_TASK_STACK     32768
#define MABY_XCP_IDLE_MS        1u
#define MABY_XCP_QUEUE_SIZE     (16u * 1024u)
#define MABY_XCP_CRM_RETRIES    10u

typedef struct MABY MABY;
typedef struct MABY_XCP_HDL MABY_XCP_HDL;

MABY_XCP_HDL* maby_xcp_create(uint8_t channel, MABY* model);
MABY_RET maby_xcp_free(MABY_XCP_HDL* hdl);

void maby_xcp_event(MABY_XCP_HDL* hdl);

#endif


