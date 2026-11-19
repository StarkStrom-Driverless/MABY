#include "maby_output.h"
#include "maby_common_makros.h"
#include <drivers/gpio.h>
#include <drivers/hw_include/cslr_soc.h>

#define GPIO_BANK_STRADE 0x1000

MABY_RET maby_output_create(MABY_PIN pin_id) {
    (void) pin_id;
    return MABY_OK;
}

void maby_output_write(MABY_PIN pin_id, bool state) {
    uint32_t baseAddr = CSL_GPIO0_U_BASE + BANK(pin_id) * GPIO_BANK_STRADE;
    uint32_t pinNum = ID(pin_id);

    if (state == true) {
        GPIO_pinWriteHigh(baseAddr, pinNum);
    } else {
        GPIO_pinWriteLow(baseAddr, pinNum);
    }
}

MABY_RET maby_output_destroy(MABY_PIN pin_id) {
    (void) pin_id;
    return MABY_OK;
}
