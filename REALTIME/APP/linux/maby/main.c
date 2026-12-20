#include "main_model.h"
#include "maby_bsp.h"
#include "main_eth.h"
#include "main_can.h"
#include <stddef.h>
#include <stdio.h>
#include "maby_thread.h"

static char* cmd_args_model[] = {
    "maby_model",
    "--xcp", "6:F",
    "--perf", " ",
    NULL
};

static char* cmd_args_eth[] = {
    "maby_eth",
    "--dest-ip", "127.0.0.1", 
    "--dest-port", "6969",
    "--host-port", "6767",
    "--verbose", "0",
    NULL
};

static char* cmd_args_can[] = {
    "maby_can",
    "--can-channel", "0:1000000:DE", 
    "--can-channel", "1:1000000:DE",
    "--can-channel", "2:1000000:DE",
    "--can-channel", "3:1000000:DE", 
    "--can-channel", "4:1000000:DE", 
    "--canfd-channel", "6:1000000:P",
    NULL
};

#define CMD_CNT(c) ((int)(sizeof(c) / sizeof(c[0])) - 1)

void* main_model_task(MABY_THREAD_HDL* self, void* args) {
    main_model_start(CMD_CNT(cmd_args_model), cmd_args_model);
    return NULL;
}

void* main_can_task(MABY_THREAD_HDL* self, void* args) {
    main_can_start(CMD_CNT(cmd_args_can), cmd_args_can);
    return NULL;
}

void* main_eth_task(MABY_THREAD_HDL* self, void* args) {
    main_eth_start(CMD_CNT(cmd_args_eth), cmd_args_eth);
    return NULL;
}

int main(int argc, char** argv) {


    MABY_THREAD_HDL* model_thread = maby_thread_create(4096, 10, main_model_task, NULL);
    MABY_THREAD_HDL* eth_thread = maby_thread_create(4096, 9, main_eth_task, NULL);
    MABY_THREAD_HDL* can_thread = maby_thread_create(4096, 8, main_can_task, NULL);



    maby_bsp_wait_exit();

    main_model_stop();
    main_eth_stop();
    main_can_stop();
    
    return 0;
}
