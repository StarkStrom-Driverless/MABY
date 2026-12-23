#include "maby_output.h"
#include "maby_common_makros.h"
#include "../pinmux/maby_pinmux.h"
#include <drivers/gpio.h>
#include <drivers/hw_include/cslr_soc.h>

#define GPIO_BANK_STRADE 0x1000

MABY_RET maby_output_create(MABY_PIN pin_id) {
    if (BANK(pin_id) >= MABY_PINMUX_GPIO_CORES || ID(pin_id) >= MABY_PINMUX_GPIO_PINS) return MABY_ERR;

    uint32_t baseAddr = CSL_GPIO0_U_BASE + BANK(pin_id) * GPIO_BANK_STRADE;
    uint32_t pinNum = ID(pin_id);

    GPIO_pinWriteLow(baseAddr, pinNum);
    GPIO_setDirMode(baseAddr, pinNum, GPIO_DIRECTION_OUTPUT);
    return maby_pinmux_gpio(pin_id, PIN_PULL_DISABLE);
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
