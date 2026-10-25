#include "maby_output.h"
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

int32_t maby_output_create(MABY_PIN pin_id) {

    if (mkdir("dev/output/", 0755) == -1 && errno != EEXIST) {
        MABY_PRINT(MABY_LOG_INFO, "Folder already exists");
        return 1;
    }

    if (g_output_hdl == NULL) {
        g_output_hdl = maby_common_io_hdl_create(maby_output_t);
    }

    if (maby_common_io_add(g_output_hdl, pin_id) != MABY_OK) {
        return -1;
    }

    return 0;
}

void maby_output_write(MABY_PIN pin_id, bool state) {
    if (g_output_hdl == NULL) {
        return;
    }

    IO* output = maby_common_io_get(g_output_hdl, pin_id);
    if (output == NULL) {
        return;
    }

    char o[2] = { state ? '1' : '0', '\n' };
    ssize_t len = write(output->fd, o, sizeof(o));

    if (len == (ssize_t) sizeof(o)) {
        output->full = false;
    } else if (!output->full) {
        output->full = true;
        MABY_PRINT(MABY_LOG_ERROR, "Error in setting output %s, dropping data until read", output->name);
    }
}

MABY_RET maby_output_destroy(MABY_PIN pin_id) {
    maby_common_io_hdl_destroy(&g_output_hdl, pin_id);
    rmdir("dev/output/");
    return MABY_OK;
}
