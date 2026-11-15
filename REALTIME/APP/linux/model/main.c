#include "main_model.h"
#include "maby_bsp.h"

int main(int argc, char** argv) {
    if (main_model_start(argc, argv) != 0) {
        return 1;
    }

    maby_bsp_wait_exit();

    return main_model_stop();
}
