#include "maby_isr.h"
#include "maby_mem.h"
#include "maby_thread.h"

#include <net/if.h>
#include <poll.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <linux/can.h>
#include <linux/can/raw.h>

#define MABY_ISR_PRIO      11
#define MABY_ISR_STACK     4096
#define MABY_ISR_POLL_MS   50
#define MABY_ISR_DRAIN_US  1000

struct MABY_ISR_HDL {
    int fd;
    MABY_THREAD_HDL* thread;
    MABY_SEM_HDL* sem;
};



static void* maby_isr_task(MABY_THREAD_HDL* self, void* args) {
    MABY_ISR_HDL* hdl = args;
    struct pollfd pfd = { .fd = hdl->fd, .events = POLLIN };

    while (maby_thread_alive(self)) {
        if (poll(&pfd, 1, MABY_ISR_POLL_MS) <= 0 || !(pfd.revents & POLLIN)) continue;

        maby_sem_post(hdl->sem);

        struct timespec ts = { 0, MABY_ISR_DRAIN_US * 1000L };
        while (maby_thread_alive(self) && poll(&pfd, 1, 0) > 0 && (pfd.revents & POLLIN)) {
            nanosleep(&ts, NULL);
        }
    }

    return NULL;
}



static MABY_RET maby_isr_mcan_attach(MABY_MCAN can, int* fd) {

    struct ifreq ifr = {0};
    struct sockaddr_can addr = { .can_family = AF_CAN };

    switch (can) {
        case MABY_ISR_MCAN0:
        case MABY_ISR_MCAN1:
        case MABY_ISR_MCAN2:
        case MABY_ISR_MCAN3:
        case MABY_ISR_MCAN4:
        case MABY_ISR_MCAN5:
        case MABY_ISR_MCAN6: {
            *fd = socket(PF_CAN, SOCK_RAW | SOCK_NONBLOCK, CAN_RAW);
            if (*fd < 0) goto err_1;

            snprintf(ifr.ifr_name, sizeof(ifr.ifr_name), "can%u", can);

            if (ioctl(*fd, SIOCGIFINDEX, &ifr) < 0) goto err_2;
            addr.can_ifindex = ifr.ifr_ifindex;
            if (bind(*fd, (struct sockaddr*) &addr, sizeof(addr)) < 0) goto err_2;
            break;
        }

        default: goto err_1;
    }

    return MABY_OK;


err_2:
    close(*fd);
err_1:
    return MABY_ERR;
}

MABY_ISR_HDL* maby_isr_attach(MABY_ISR isr_type, uint32_t id, MABY_SEM_HDL* sem) {
    if (sem == NULL) goto err_1;

    MABY_ISR_HDL* hdl = (MABY_ISR_HDL*)maby_mem_calloc(sizeof(MABY_ISR_HDL));
    if (hdl == NULL) goto err_1;

    hdl->sem = sem;

    MABY_THREAD_FUNC func;

    switch (isr_type) {
        case MABY_ISR_TYPE_MCAN: {
            if (maby_isr_mcan_attach(id, &hdl->fd) == MABY_ERR) goto err_2;
            func = maby_isr_task;
            break;
        }

        case MABY_ISR_TYPE_IPC: goto err_2;

        default: goto err_2; break;
    }


    hdl->thread = maby_thread_create(MABY_ISR_STACK, MABY_ISR_PRIO, func, hdl);
    if (hdl->thread == NULL) goto err_3;

    return hdl;

err_3:
    close(hdl->fd);
err_2:
    maby_mem_free(hdl);
err_1:
    return NULL;
}

MABY_RET maby_isr_detach(MABY_ISR_HDL* hdl) {
    if (hdl == NULL) goto err_1;

    maby_thread_destroy(hdl->thread);
    close(hdl->fd);
    maby_mem_free(hdl);

    return MABY_OK;

err_1:
    return MABY_ERR;
}
