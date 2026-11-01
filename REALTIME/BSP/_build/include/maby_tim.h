#ifndef _MABY_TIM_H_
#define _MABY_TIM_H_

#include "maby_common.h"

#define MABY_TIM_RES_100NS 100u
#define MABY_TIM_RES_1US 1000u

#ifndef MABY_TIM_RESOLUTION_NS
#define MABY_TIM_RESOLUTION_NS MABY_TIM_RES_1US
#endif

MABY_RET maby_tim_init(uint32_t resolution_ns);
uint32_t maby_tim_resolution_ns(void);
uint64_t maby_tim_get(void);

#endif
