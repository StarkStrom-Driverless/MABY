#ifndef _MABY_CANFD_LL_H_
#define _MABY_CANFD_LL_H_

#include "maby_common.h"
#include "maby_can_ll.h"

typedef struct MABY_CANFD_LL_HDL MABY_CANFD_LL_HDL;



MABY_CANFD_LL_HDL* maby_canfd_ll_init(uint8_t channel, uint32_t baudrate, uint32_t data_baudrate);
MABY_RET maby_canfd_ll_deinit(MABY_CANFD_LL_HDL* hdl);

MABY_RET maby_canfd_ll_set_baudrate(MABY_CANFD_LL_HDL* hdl, uint32_t baudrate, uint32_t data_baudrate);
MABY_RET maby_canfd_ll_start(MABY_CANFD_LL_HDL* hdl);
MABY_RET maby_canfd_ll_stop(MABY_CANFD_LL_HDL* hdl);

MABY_RET maby_canfd_ll_read_frame(MABY_CANFD_LL_HDL* hdl, MABY_CANFD_FRAME* frame);
MABY_RET maby_canfd_ll_write_frame(MABY_CANFD_LL_HDL* hdl, const MABY_CANFD_FRAME* frame);
int32_t maby_canfd_ll_get_received_frames(MABY_CANFD_LL_HDL* hdl);
MABY_RET maby_canfd_ll_get_status(MABY_CANFD_LL_HDL* hdl, MABY_CAN_LL_STATUS* status);

#endif
