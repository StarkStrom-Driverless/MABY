#ifndef _MABY_OUTPUT_H_
#define _MABY_OUTPUT_H_

#include "common.h"
#include <stdbool.h>


int32_t maby_output_init(maby_pin_id_t pin_id);
void maby_output_write(maby_pin_id_t pin_id, bool state);

#endif
