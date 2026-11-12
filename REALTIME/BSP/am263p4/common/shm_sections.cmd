    .bss.maby_shm                   (NOLOAD) : {} > MABY_SHM_MEM
    .bss.user_shared_mem            (NOLOAD) : {} > USER_SHM_MEM
    .bss.log_shared_mem             (NOLOAD) : {} > LOG_SHM_MEM
    .bss.ipc_vring_mem              (NOLOAD) : {} > RTOS_NORTOS_IPC_SHM_MEM
    .bss.sipc_hsm_queue_mem         (NOLOAD) : {} > MAILBOX_HSM
    .bss.sipc_secure_host_queue_mem (NOLOAD) : {} > MAILBOX_R5F
