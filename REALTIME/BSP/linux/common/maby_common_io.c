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



IO_HDL* g_input_hdl = NULL;
IO_HDL* g_output_hdl = NULL;
IO_HDL* g_adc_hdl = NULL;
IO_HDL* g_pwm_hdl = NULL;

/*---------------------------------------------------------------------------*/

IO_HDL* maby_common_io_hdl_create(io_type type) {
    IO_HDL* hdl = maby_mem_calloc(sizeof(IO_HDL));
    if (hdl == NULL) {
        return NULL;
    }

    hdl->cnt = 0;
    hdl->active = true;
    hdl->type = type;

    return hdl;
}

MABY_RET maby_common_io_add(IO_HDL* hdl, MABY_PIN pin_id) {
    if (hdl == NULL || hdl->cnt >= MAX_FILES) {
        return MABY_ERR;
    }

    IO* input = maby_mem_calloc(sizeof(IO));
    if (input == NULL) {
        return MABY_ERR;
    }

    char* name = (char*) maby_mem_malloc(sizeof(char) * MAX_NAME_LEN);
    if (name == NULL) {
        maby_mem_free(input);
        return MABY_ERR;
    }

    const char* type = NULL;

    switch(hdl->type) {
        case maby_input_t: type = "input"; break;
        case maby_output_t: type = "output"; break;
        case maby_adc_t: type = "adc"; break;
        case maby_pwm_t: type = "pwm"; break;
        default:
            MABY_PRINT(MABY_LOG_ERROR, "Unknown pin-type");
            maby_mem_free(name);
            maby_mem_free(input);
            return MABY_ERR;
    }

    snprintf(name, MAX_NAME_LEN, "dev/%s/%c%d",
        type,
        (char) ('A' + BANK(pin_id)),
        ID(pin_id)
    );

    input->name = name;

    struct stat st;
    if (stat(name, &st) == 0 && !S_ISFIFO(st.st_mode)) {
        unlink(name);
    }
    if (mkfifo(name, 0666) == -1 && errno != EEXIST) {
        MABY_PRINT(MABY_LOG_ERROR, "cant create pipe: %s", name);
        maby_mem_free(name);
        maby_mem_free(input);
        return MABY_ERR;
    }

    int fd = open(name, O_RDWR | O_NONBLOCK);
    if (fd == -1) {
        MABY_PRINT(MABY_LOG_ERROR, "cant open file: %s", name);
        maby_mem_free(name);
        maby_mem_free(input);
        return MABY_ERR;
    }

    input->fd = fd;
    input->pin = pin_id;
    hdl->inputs[hdl->cnt++] = input;

    return MABY_OK;
}

IO* maby_common_io_get(IO_HDL* hdl, MABY_PIN pin) {
    for (int i = 0; i < hdl->cnt; i++) {
        IO* tmp = hdl->inputs[i];
        if (tmp->pin == pin) return tmp;
    }
    return NULL;
}




MABY_RET maby_common_io_hdl_destroy(IO_HDL** hdl, MABY_PIN pin) {
    if (hdl == NULL || *hdl == NULL) {
        return MABY_ERR;
    }

    IO_HDL* h = *hdl;

    if (h->active == false) return MABY_OK;

    for (int i = 0; i < h->cnt; i++) {
        IO* input = h->inputs[i];

        unlink(input->name);
        close(input->fd);
        maby_mem_free(input->name);
        maby_mem_free(input);
    }

    maby_mem_free(h);
    *hdl = NULL;

    return MABY_OK;
}
