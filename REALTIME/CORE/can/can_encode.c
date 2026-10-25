#include "can_encode.h"
#include "maby_can.h"
#include "can.h"

void* maby_can_encode_task(MABY_THREAD_HDL* self, void* args) {
    MABY_CAN* hdl = args;
    int32_t code;

    while (maby_thread_alive(self)) {
        int32_t code = maby_ipc_wait(hdl->can_ipc_hdl);

        if (code == MABY_TIMEOUT) continue;
        if (code == MABY_ERR) goto err_1;

        switch (code) {
            case MABY_IPC_MSG_NONE: 
                char* data = (char*)maby_shm_get(hdl->can_shm_hdl);
                //MABY_PRINT(MABY_LOG_INFO, "%s", data);
                break;

            case MABY_IPC_MSG_CORE0EXIT:
                goto err_1;
        }
    }

err_1:
    return NULL;
}
