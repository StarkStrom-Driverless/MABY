set(MABY_BSP_TGTCFG_INCLUDE ${MABY_ROOT}/BSP/linux/tgtcfg)

set(MABY_BSP_SOURCES_COMMON
    ${MABY_ROOT}/BSP/linux/common/maby_common_io.c
    ${MABY_ROOT}/BSP/linux/ipc/maby_ipc.c
    ${MABY_ROOT}/BSP/linux/shm/maby_shm.c
    ${MABY_ROOT}/BSP/linux/isr/maby_isr.c
    ${MABY_ROOT}/BSP/linux/isr/maby_isr_mcan.c
    ${MABY_ROOT}/BSP/linux/isr/maby_isr_mcanfd.c
    ${MABY_ROOT}/BSP/linux/isr/maby_isr_timer.c
    ${MABY_ROOT}/BSP/linux/can_ll/maby_can_ll.c
    ${MABY_ROOT}/BSP/linux/canfd_ll/maby_canfd_ll.c
    ${MABY_ROOT}/BSP/linux/can_stb/maby_can_stb.c
    ${MABY_ROOT}/BSP/linux/tim/maby_tim.c
    ${MABY_ROOT}/BSP/linux/pmu/maby_pmu.c
    ${MABY_ROOT}/BSP/linux/uart/maby_uart.c
    ${MABY_ROOT}/BSP/linux/info/maby_hw_info.c
    ${MABY_ROOT}/BSP/linux/tgtcfg/maby_tgtcfg_table.c

    ${MABY_ROOT}/BSP/linux/input/maby_input.c
    ${MABY_ROOT}/BSP/linux/output/maby_output.c
    ${MABY_ROOT}/BSP/linux/adc/maby_adc.c
    ${MABY_ROOT}/BSP/linux/pwm/maby_pwm.c
    ${MABY_ROOT}/BSP/linux/flash/maby_flash.c
    ${MABY_ROOT}/BSP/linux/boot_ll/maby_boot_ll.c
)

set(MABY_BSP_SOURCES_model ${MABY_BSP_SOURCES_COMMON})
set(MABY_BSP_SOURCES_can   ${MABY_BSP_SOURCES_COMMON})
set(MABY_BSP_SOURCES_eth   ${MABY_BSP_SOURCES_COMMON})

function(maby_bsp_add_image_targets)
endfunction()

set(MABY_BSP_HELP)
