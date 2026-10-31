set(MABY_BSP_SOURCES
    ${MABY_ROOT}/BSP/linux/bsp/maby_bsp.c
    ${MABY_ROOT}/BSP/linux/mem/maby_mem.c
    ${MABY_ROOT}/BSP/linux/sem/maby_sem.c
    ${MABY_ROOT}/BSP/linux/mtx/maby_mtx.c
    ${MABY_ROOT}/BSP/linux/tim/maby_tim.c
    ${MABY_ROOT}/BSP/linux/thread/maby_thread.c
    ${MABY_ROOT}/BSP/linux/ipc/maby_ipc.c
    ${MABY_ROOT}/BSP/linux/shm/maby_shm.c
    ${MABY_ROOT}/BSP/linux/isr/maby_isr.c
    ${MABY_ROOT}/BSP/linux/can/maby_can.c

    ${MABY_ROOT}/BSP/linux/input/maby_input.c
    ${MABY_ROOT}/BSP/linux/output/maby_output.c
    ${MABY_ROOT}/BSP/linux/adc/maby_adc.c
    ${MABY_ROOT}/BSP/linux/pwm/maby_pwm.c

    ${MABY_ROOT}/BSP/common/print/linux/maby_print.c
    ${MABY_ROOT}/BSP/common/assert/linux/maby_assert.c
)
