#include "maby_pwm.h"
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


MABY_RET maby_pwm_core_init(uint8_t core, uint16_t prescaler, uint32_t max_counter) {
    (void) core;
    (void) prescaler;
    (void) max_counter;
    return MABY_OK;
}

MABY_RET maby_pwm_core_update(uint8_t core) {
    (void) core;
    return MABY_OK;
}

MABY_RET maby_pwm_core_destroy(uint8_t core) {
    (void) core;
    return MABY_OK;
}

/*---------------------------------------------------------------------------*/

MABY_RET maby_pwm_channel_init(uint8_t core, uint8_t channel) {

    if (mkdir("dev/pwm/", 0755) == -1 && errno != EEXIST) {
        MABY_PRINT(MABY_LOG_INFO, "Folder already exists");
        return MABY_ERR;
    }

    if (g_pwm_hdl == NULL) {
        g_pwm_hdl = maby_common_io_hdl_create(maby_pwm_t);
    }

    if (maby_common_io_add(g_pwm_hdl, PIN('A' + core, channel)) != MABY_OK) {
        return MABY_ERR;
    }

    return MABY_OK;
}

MABY_RET maby_pwm_channel_update(uint8_t core, uint8_t channel, double value) {
    if (g_pwm_hdl == NULL) {
        return MABY_ERR;
    }

    IO* output = maby_common_io_get(g_pwm_hdl, PIN('A' + core, channel));
    if (output == NULL) {
        return MABY_ERR;
    }

    if (value > 100.0f) {
        value = 100.0f;
    }
    else if (value < 0.0f) {
        value = 0.0f;
    }

    char tmp[32];
    int size = snprintf(tmp, sizeof(tmp), "%f\n", (float)value);

    ssize_t len = write(output->fd, tmp, (size_t) size);

    if (len == size) {
        output->full = false;
    } else if (!output->full) {
        output->full = true;
        MABY_PRINT(MABY_LOG_ERROR, "Error in setting output %s, dropping data until read", output->name);
    }
    return MABY_OK;
}

MABY_RET maby_pwm_channel_destroy(uint8_t core, uint8_t channel) {
    maby_common_io_hdl_destroy(&g_pwm_hdl, PIN('A' + core, channel));
    rmdir("dev/pwm/");
    return MABY_OK;
}
