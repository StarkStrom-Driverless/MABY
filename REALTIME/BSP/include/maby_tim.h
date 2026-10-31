#ifndef _MABY_TIM_H_
#define _MABY_TIM_H_

#include "maby_common.h"

MABY_RET maby_tim_init(uint32_t resolution_us);
uint64_t maby_tim_get(void);

#endif
