#ifndef _MABY_POLL_H_
#define _MABY_POLL_H_

#include "maby_common.h"

#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h>

#define MABY_POLL_DEFAULT_TIMEOUT_MS 100

typedef struct MABY_POLL_HDL MABY_POLL_HDL;

typedef enum {
    MABY_POLL_TIMEOUT_MS,
    MABY_POLL_FD_IN,
    MABY_POLL_FD_REMOVE
}MABY_POLL_ARGS_T;

MABY_POLL_HDL* maby_poll_create(uint32_t max_fds);
MABY_RET maby_poll_free(MABY_POLL_HDL* hdl);

MABY_RET maby_poll_args(MABY_POLL_HDL* hdl, MABY_POLL_ARGS_T flag, ...);

MABY_RET maby_poll_wait(MABY_POLL_HDL* hdl);
bool maby_poll_ready(MABY_POLL_HDL* hdl, int fd);

#endif
