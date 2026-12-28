#define _POSIX_C_SOURCE 200809L

#include "main_model.h"
#include "main_eth.h"
#include "main_can.h"
#include "maby_thread.h"
#include "maby_sem.h"

#include <pthread.h>
#include <signal.h>
#include <stddef.h>
#include <time.h>

#define MAIN_EXIT_POLL_MS 100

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
    "--canfd-channel", "6:1000000:1000000:P",
    NULL
};

#define CMD_CNT(c) ((int)(sizeof(c) / sizeof(c[0])) - 1)

static void* main_model_task(MABY_THREAD_HDL* self, void* args) {
    MABY_SEM_HDL* model_done = args;
    main_model_run(self, CMD_CNT(cmd_args_model), cmd_args_model);
    maby_sem_post(model_done);
    return NULL;
}

static void* main_can_task(MABY_THREAD_HDL* self, void* args) {
    (void)args;
    main_can_run(self, CMD_CNT(cmd_args_can), cmd_args_can);
    return NULL;
}

static void* main_eth_task(MABY_THREAD_HDL* self, void* args) {
    (void)args;
    main_eth_run(self, CMD_CNT(cmd_args_eth), cmd_args_eth);
    return NULL;
}

int main(void) {
    sigset_t exit_set;
    sigemptyset(&exit_set);
    sigaddset(&exit_set, SIGINT);
    sigaddset(&exit_set, SIGTERM);

    if (pthread_sigmask(SIG_BLOCK, &exit_set, NULL) != 0) return 1;

    MABY_SEM_HDL* model_done = maby_sem_create(0);
    if (model_done == NULL) return 1;

    MABY_THREAD_HDL* model_thread = maby_thread_create(4096, 10, main_model_task, model_done);
    MABY_THREAD_HDL* eth_thread = maby_thread_create(4096, 9, main_eth_task, NULL);
    MABY_THREAD_HDL* can_thread = maby_thread_create(4096, 8, main_can_task, NULL);

    struct timespec poll = { 0, MAIN_EXIT_POLL_MS * 1000000L };
    while (maby_sem_try_wait(model_done) != MABY_OK) {
        if (sigtimedwait(&exit_set, NULL, &poll) > 0) break;
    }

    maby_thread_destroy(model_thread);
    maby_thread_destroy(eth_thread);
    maby_thread_destroy(can_thread);

    maby_sem_free(model_done);

    return 0;
}
