#include "maby_input.h"

#include <stdio.h>

int32_t maby_input_create(MABY_PIN pin_id) {
    printf("------------------- \n");
    printf("INIT INPUT %c%d \n", (char) BANK(pin_id), ID(pin_id));
    return 0;
}

void maby_input_read(MABY_PIN pin_id, bool* state) {
    static bool toggle = false;

    toggle = !toggle;
    *state = toggle;

    printf("%c%d -> %s \n", (char) BANK(pin_id), ID(pin_id), *state ? "ON" : "OFF");
}
