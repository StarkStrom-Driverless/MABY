#ifndef _MABY_OUTPUT_H_
#define _MABY_OUTPUT_H_

#include "maby_common.h"
#include <stdbool.h>


int32_t maby_output_create(MABY_PIN pin_id);
MABY_RET maby_output_destroy(MABY_PIN pin_id);
void maby_output_write(MABY_PIN pin_id, bool state);

#endif
