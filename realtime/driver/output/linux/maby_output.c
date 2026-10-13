#include "maby_output.h"

#include <stdio.h>

int32_t maby_output_create(MABY_PIN pin_id) {
    printf("------------------- \n");
    printf("INIT OUTPUT %c%d \n", (char) BANK(pin_id), ID(pin_id));
    return 0;
}

void maby_output_write(MABY_PIN pin_id, bool state) {
    printf("%c%d = %s \n", (char) BANK(pin_id), ID(pin_id), state ? "ON" : "OFF");
    fflush(stdout);
}
