#ifndef _MABY_BSP_H_
#define _MABY_BSP_H_

#include "maby_common.h"

/* Board/OS startup. Must be called first from the target specific main. */
MABY_RET maby_bsp_init(void);

/* Blocks until the target requests termination (linux: SIGINT/SIGTERM). */
void maby_bsp_wait_exit(void);

void maby_bsp_halt(void) __attribute__((noreturn));

#endif
