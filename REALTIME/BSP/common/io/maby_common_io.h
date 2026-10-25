#ifndef _MABY_COMMON_IO_H_
#define _MABY_COMMON_IO_H_

#include "maby_common_makros.h"

#define MAX_FILES 32
#define MAX_NAME_LEN 32

typedef enum {
    maby_input_t,
    maby_output_t,
    maby_adc_t,
    maby_pwm_t
}io_type;

typedef struct {
    MABY_PIN pin;
    char* name;
    int fd;
    uint16_t state;
    bool full;
}IO;

typedef struct {
    io_type type;
    bool active;
    int cnt;
    IO *inputs[MAX_FILES];
}IO_HDL;

extern IO_HDL* g_input_hdl;
extern IO_HDL* g_output_hdl;
extern IO_HDL* g_adc_hdl;
extern IO_HDL* g_pwm_hdl;

IO_HDL* maby_common_io_hdl_create(io_type type);
MABY_RET maby_common_io_add(IO_HDL* hdl, MABY_PIN pin_id);
IO* maby_common_io_get(IO_HDL* hdl, MABY_PIN pin);
MABY_RET maby_common_io_hdl_destroy(IO_HDL** hdl, MABY_PIN pin);

#endif