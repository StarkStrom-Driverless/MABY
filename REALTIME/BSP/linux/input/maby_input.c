#include "maby_input.h"
#include "maby_mem.h"
#include "maby_common.h"

#include <stdio.h>
#include <string.h>

#include <stdlib.h>
#include <fcntl.h>
#include <poll.h>
#include <unistd.h>
#include <sys/stat.h>
#include <errno.h>


MABY_RET maby_input_create(MABY_PIN pin_id, MABY_INPUT_PULL pull) {
    (void) pull;


    if (mkdir("dev/input/", 0755) == -1 && errno != EEXIST) {
        MABY_PRINT(MABY_LOG_INFO, "Folder already exists");
        return 1;
    }

    if (g_input_hdl == NULL) {
        g_input_hdl = maby_common_io_hdl_create(maby_input_t);
    }

    if (maby_common_io_add(g_input_hdl, pin_id) != MABY_OK) {
        return -1;
    }


    return 0;
}

void maby_input_read(MABY_PIN pin_id, bool* state) {

    if (g_input_hdl == NULL) {
        return;
    }

    IO* input = maby_common_io_get(g_input_hdl, pin_id);
    if (input == NULL) {
        return;
    }

    char buf[32];
    ssize_t len;
    while ((len = read(input->fd, buf, sizeof(buf))) > 0) {
        for (ssize_t i = 0; i < len; i++) {
            if (buf[i] == '0') {
                input->state = false;
            } else if (buf[i] == '1') {
                input->state = true;
            }
        }
    }

    *state = input->state;
}

MABY_RET maby_input_destroy(MABY_PIN pin_id) {
    maby_common_io_hdl_destroy(&g_input_hdl, pin_id);
    rmdir("dev/input/");
    return MABY_OK;
}
