#ifndef _COMMON_H_
#define _COMMON_H_

#include <stdint.h>
#include <stdbool.h>


typedef int16_t MABY_PIN;
typedef int32_t MABY_RET;

#define MABY_OK 0
#define MABY_ERR -1
#define MABY_TIMEOUT -2

#define PIN(bank, id) (((bank) << 4) | (id))
#define BANK(pin_id) ((pin_id) >> 4)
#define ID(pin_id) ((pin_id) & 0x0F)

/**
 * IO
 */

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