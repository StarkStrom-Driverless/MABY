#include "main_can.h"
#include "maby_bsp.h"

int main(int argc, char** argv) {
    if (main_can_start(argc, argv) != 0) {
        return 1;
    }

    maby_bsp_wait_exit();

    return main_can_stop();
}
