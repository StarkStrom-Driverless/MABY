#ifndef _CANFD_FLOW_H_
#define _CANFD_FLOW_H_

#include "maby_thread.h"

/* Thread fuer einen CANFD-Kanal mit PASS. args = MABY_CAN_CHANNEL* */
void* maby_canfd_flow_task(MABY_THREAD_HDL* self, void* args);

#endif
