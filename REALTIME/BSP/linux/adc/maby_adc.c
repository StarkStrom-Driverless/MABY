#include "maby_adc.h"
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

#define MABY_ADC_BUF_LEN 256

MABY_RET maby_adc_core_init(uint8_t core, uint16_t prescaler) {
    (void) core;
    (void) prescaler;
    return MABY_OK;
}

MABY_RET maby_adc_core_update(uint8_t core) {
    (void) core;
    return MABY_OK;
}

MABY_RET maby_adc_core_destroy(uint8_t core) {
    (void) core;
    return MABY_OK;
}

/*---------------------------------------------------------------------------*/

static void maby_adc_parse(IO* io, char* buf) {
    char* start = buf;
    char* end;

    while ((end = strchr(start, '\n')) != NULL) {
        *end = '\0';

        char* tail;
        errno = 0;
        long val = strtol(start, &tail, 10);
        if (tail != start && *tail == '\0' && errno == 0 && val >= 0 && val <= UINT16_MAX) {
            io->state = (uint16_t) val;
        }

        start = end + 1;
    }
}

MABY_RET maby_adc_channel_init(uint8_t core, uint8_t channel) {
    MABY_PIN pin_id = PIN('A' + core, channel);

    if (mkdir("dev/adc/", 0755) == -1 && errno != EEXIST) {
        return MABY_ERR;
    }

    if (g_adc_hdl == NULL) {
        g_adc_hdl = maby_common_io_hdl_create(maby_adc_t);
        if (g_adc_hdl == NULL) {
            return MABY_ERR;
        }
    }

    if (maby_common_io_get(g_adc_hdl, pin_id) != NULL) {
        return MABY_OK;
    }

    return maby_common_io_add(g_adc_hdl, pin_id);
}

MABY_RET maby_adc_channel_update(uint8_t core, uint8_t channel, uint16_t* value) {
    if (g_adc_hdl == NULL) {
        return MABY_ERR;
    }

    IO* io = maby_common_io_get(g_adc_hdl, PIN('A' + core, channel));
    if (io == NULL) {
        return MABY_ERR;
    }

    char buf[MABY_ADC_BUF_LEN];
    size_t len = 0;
    ssize_t n;
    while (len < sizeof(buf) - 1 && (n = read(io->fd, buf + len, sizeof(buf) - 1 - len)) > 0) {
        len += (size_t) n;
    }
    buf[len] = '\0';

    maby_adc_parse(io, buf);

    *value = io->state;

    return MABY_OK;
}

MABY_RET maby_adc_channel_destroy(uint8_t core, uint8_t channel) {
    maby_common_io_hdl_destroy(&g_adc_hdl, PIN('A' + core, channel));
    rmdir("dev/adc/");
    return MABY_OK;
}
