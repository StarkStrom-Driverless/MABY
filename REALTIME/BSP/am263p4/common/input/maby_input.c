#include "maby_input.h"
#include "maby_common_makros.h"
#include <drivers/gpio.h>
#include <drivers/hw_include/cslr_soc.h>

#define GPIO_BANK_STRADE 0x1000

MABY_RET maby_input_create(MABY_PIN pin_id) {
    (void) pin_id;
    return MABY_OK;
}

void maby_input_read(MABY_PIN pin_id, bool* state) {
    (void) pin_id;
    (void) state;
    uint32_t baseAddr = CSL_GPIO0_U_BASE + BANK(pin_id) * GPIO_BANK_STRADE;
    uint32_t pinNum = ID(pin_id);

    uint32_t val = GPIO_pinRead(baseAddr, pinNum);
    *state = (val)?true:false;
}

MABY_RET maby_input_destroy(MABY_PIN pin_id) {
    (void) pin_id;
    return MABY_OK;
}
