set(MABY_BSP_BOARD lp CACHE STRING "Board folder below BSP/am263p4 (lp)")

include(${MABY_ROOT}/BSP/_build/sysconfig.cmake)

set(MABY_BSP_CORE_model r5fss0_0)
set(MABY_BSP_CORE_can   r5fss1_0)
set(MABY_BSP_CORE_eth   r5fss1_1)

set(MABY_BSP_SOURCES_COMMON
    ${MABY_ROOT}/BSP/am263p4/common/bsp/maby_bsp.c
    ${MABY_ROOT}/BSP/am263p4/common/uart/maby_uart.c
    ${MABY_ROOT}/BSP/am263p4/common/input/maby_input.c
    ${MABY_ROOT}/BSP/am263p4/common/output/maby_output.c
    ${MABY_ROOT}/BSP/am263p4/common/ipc/maby_ipc.c
    ${MABY_ROOT}/BSP/am263p4/common/shm/maby_shm.c
    ${MABY_ROOT}/BSP/am263p4/common/isr/maby_isr.c
    ${MABY_ROOT}/BSP/am263p4/common/isr/maby_isr_timer.c
    ${MABY_ROOT}/BSP/am263p4/common/isr/maby_isr_mcan.c
    ${MABY_ROOT}/BSP/am263p4/common/can_ll/maby_can_ll.c
    ${MABY_ROOT}/BSP/am263p4/common/canfd_ll/maby_canfd_ll.c
    ${MABY_ROOT}/BSP/am263p4/common/tim/maby_tim.c
    ${MABY_ROOT}/BSP/am263p4/common/adc/maby_adc.c
    ${MABY_ROOT}/BSP/am263p4/common/pwm/maby_pwm.c
    ${MABY_ROOT}/BSP/am263p4/common/flash/maby_flash.c
    ${MABY_ROOT}/BSP/am263p4/${MABY_BSP_BOARD}/flash/maby_flash_cfg.c
    ${MABY_ROOT}/BSP/am263p4/common/boot_ll/maby_boot_ll.c
    ${MABY_ROOT}/BSP/am263p4/${MABY_BSP_BOARD}/boot_ll/maby_boot_cfg.c
    ${MABY_ROOT}/BSP/am263p4/${MABY_BSP_BOARD}/can_stb/maby_can_stb.c
    ${MABY_ROOT}/BSP/am263p4/${MABY_BSP_BOARD}/can_map/maby_can_map.c
)

set(MABY_BSP_INCLUDES_COMMON
    ${MCU_PLUS_SDK_PATH}/source
    ${MCU_PLUS_SDK_PATH}/source/kernel/freertos/FreeRTOS-Kernel/include
    ${MCU_PLUS_SDK_PATH}/source/kernel/freertos/portable/TI_ARM_CLANG/ARM_CR5F
    ${MCU_PLUS_SDK_PATH}/source/kernel/freertos/config/am263px/r5f
)

set(MABY_SDK_PROFILE release CACHE STRING "MCU+ SDK library profile (release, debug)")

set(MABY_BSP_SYSCFG_FILES_eth
    ti_enet_config.c
    ti_enet_dma_init.c
    ti_enet_init.c
    ti_enet_open_close.c
    ti_enet_soc.c
    ti_enet_lwipif.c
)

set(MABY_BSP_EXTRA_INCLUDES_eth
    ${MCU_PLUS_SDK_PATH}/source/board/ethphy/enet/rtos_drivers/include
    ${MCU_PLUS_SDK_PATH}/source/board/ethphy/port
    ${MCU_PLUS_SDK_PATH}/source/networking/enet
    ${MCU_PLUS_SDK_PATH}/source/networking/enet/core
    ${MCU_PLUS_SDK_PATH}/source/networking/enet/core/include
    ${MCU_PLUS_SDK_PATH}/source/networking/enet/core/include/phy
    ${MCU_PLUS_SDK_PATH}/source/networking/enet/core/include/core
    ${MCU_PLUS_SDK_PATH}/source/networking/enet/core/utils/include
    ${MCU_PLUS_SDK_PATH}/source/networking/enet/core/lwipif/inc
    ${MCU_PLUS_SDK_PATH}/source/networking/enet/hw_include
    ${MCU_PLUS_SDK_PATH}/source/networking/enet/hw_include/mdio/V4
    ${MCU_PLUS_SDK_PATH}/source/networking/enet/soc/am263px
    ${MCU_PLUS_SDK_PATH}/source/networking/lwip/lwip-stack/src/include
    ${MCU_PLUS_SDK_PATH}/source/networking/lwip/lwip-stack/contrib
    ${MCU_PLUS_SDK_PATH}/source/networking/lwip/lwip-port/include
    ${MCU_PLUS_SDK_PATH}/source/networking/lwip/lwip-port/freertos/include
    ${MCU_PLUS_SDK_PATH}/source/networking/lwip/lwip-config/am263px/enet
)

set(MABY_BSP_EXTRA_LINK_eth
    -Wl,-i${MCU_PLUS_SDK_PATH}/source/networking/enet/lib
    -Wl,-i${MCU_PLUS_SDK_PATH}/source/networking/lwip/lib
    -lenet-cpsw.am263px.r5f.ti-arm-clang.freertos.${MABY_SDK_PROFILE}.lib
    -llwipif-cpsw-freertos.am263px.r5f.ti-arm-clang.${MABY_SDK_PROFILE}.lib
    -llwip-freertos.am263px.r5f.ti-arm-clang.${MABY_SDK_PROFILE}.lib
    -llwip-contrib-freertos.am263px.r5f.ti-arm-clang.${MABY_SDK_PROFILE}.lib
)

set(MABY_BSP_LINK_COMMON
    -Wl,--ram_model
    -Wl,--reread_libs
    -Wl,--diag_suppress=10063
    -Wl,-i${MCU_PLUS_SDK_PATH}/source/kernel/freertos/lib
    -Wl,-i${MCU_PLUS_SDK_PATH}/source/drivers/lib
    -Wl,-i${MCU_PLUS_SDK_PATH}/source/board/lib
    -Wl,-i${TI_CGT_PATH}/lib
    -Wl,-i${MABY_ROOT}/BSP/am263p4/common
    -lfreertos.am263px.r5f.ti-arm-clang.${MABY_SDK_PROFILE}.lib
    -ldrivers.am263px.r5f.ti-arm-clang.freertos.${MABY_SDK_PROFILE}.lib
    -lboard.am263px.r5f.ti-arm-clang.freertos.${MABY_SDK_PROFILE}.lib
    -llibc.a
    -llibsysbm.a
)

foreach(prog model can eth)
    set(core ${MABY_BSP_CORE_${prog}})
    maby_add_sysconfig(${core} ${MABY_BSP_SYSCFG_FILES_${prog}})
    set(MABY_BSP_SOURCES_${prog}      ${MABY_BSP_SOURCES_COMMON} ${MABY_SYSCFG_SOURCES_${core}})
    set(MABY_BSP_INCLUDES_${prog}     ${MABY_BSP_INCLUDES_COMMON} ${MABY_SYSCFG_INCLUDES_${core}} ${MABY_BSP_EXTRA_INCLUDES_${prog}})
    set(linker ${MABY_ROOT}/BSP/am263p4/${MABY_BSP_BOARD}/${core}/${core}.cmd)
    set(MABY_BSP_LINK_${prog}         ${MABY_BSP_EXTRA_LINK_${prog}} ${MABY_BSP_LINK_COMMON} -Wl,-m=${CMAKE_BINARY_DIR}/${prog}.map ${linker})
    set(MABY_BSP_LINK_DEPENDS_${prog} ${linker} ${MABY_ROOT}/BSP/am263p4/common/shm_memory.cmd ${MABY_ROOT}/BSP/am263p4/common/shm_sections.cmd)
endforeach()

set(MABY_SDK_BOARD  am263px-lp   CACHE STRING   "SDK board folder of the prebuilt bootloaders (am263px-lp, am263px-cc)")
set(MABY_FLASH_PORT /dev/ttyACM0 CACHE STRING   "UART used by am263p4-flash")
set(MABY_PYTHON     python3      CACHE FILEPATH "Python for the SDK boot tools")

set(MABY_CCS_PATH   /opt/ti/ccs2101/ccs CACHE PATH "Code Composer Studio (ccs folder) for am263p4-jtag")
set(MABY_IMAGE_TAG  A                   CACHE STRING "Image tag printed by model at startup (e.g. A, B)")

set(MABY_FLASH_ADDR_SBL      0x60000000)
set(MABY_FLASH_ADDR_BOOTINFO 0x60080000)
set(MABY_FLASH_ADDR_A        0x60081000)
set(MABY_FLASH_ADDR_B        0x61081000)

set(MABY_BSP_JTAG_CORE_r5fss0_0 Cortex_R5_0)
set(MABY_BSP_JTAG_CORE_r5fss0_1 Cortex_R5_1)
set(MABY_BSP_JTAG_CORE_r5fss1_0 Cortex_R5_2)
set(MABY_BSP_JTAG_CORE_r5fss1_1 Cortex_R5_3)

set(MABY_BSP_CORE_ID_r5fss0_0 0)
set(MABY_BSP_CORE_ID_r5fss0_1 1)
set(MABY_BSP_CORE_ID_r5fss1_0 2)
set(MABY_BSP_CORE_ID_r5fss1_1 3)

function(maby_bsp_add_image_targets)
    set(boot  ${MCU_PLUS_SDK_PATH}/tools/boot)
    set(sbl   ${boot}/sbl_prebuilt/${MABY_SDK_BOARD})
    set(mcelf ${CMAKE_BINARY_DIR}/maby.mcelf)
    set(cfg   ${CMAKE_BINARY_DIR}/flash.cfg)

    set(images)
    set(progs)
    foreach(prog model can eth)
        if(TARGET ${prog})
            set(core ${MABY_BSP_CORE_${prog}})
            list(APPEND images --core-img=${MABY_BSP_CORE_ID_${core}}:$<TARGET_FILE:${prog}>)
            list(APPEND progs ${prog})
        endif()
    endforeach()

    add_custom_target(am263p4-image
        COMMAND ${MABY_PYTHON} ${boot}/multicore-elf/genimage.py ${images}
                --output=${mcelf}
                --merge-segments=true
                --tolerance-limit=0
                --ignore-context=false
                --xip=0x60000000:0x68000000
                --xlat=none
                --max-segment-size=8192
        BYPRODUCTS ${mcelf}
        COMMENT "Multicore image ${mcelf}"
        VERBATIM
    )
    add_dependencies(am263p4-image ${progs})

    file(WRITE ${cfg}
        "--flash-writer=${sbl}/sbl_uart_uniflash.release.tiimage\n"
        "--operation=flash-phy-tuning-data\n"
        "--file=${sbl}/sbl_ospi_swap.release.tiimage --operation=flash --flash-offset=0x0\n"
        "--file=${mcelf} --operation=flash-sector-write --flash-offset=0x81000\n"
    )

    add_custom_target(am263p4-flash
        COMMAND ${MABY_PYTHON} ${boot}/uart_uniflash.py -p ${MABY_FLASH_PORT} --cfg=${cfg}
        WORKING_DIRECTORY ${boot}
        USES_TERMINAL
        VERBATIM
    )
    add_dependencies(am263p4-flash am263p4-image)

    add_custom_target(am263p4-load
        COMMAND ${MABY_PYTHON} ${boot}/uart_bootloader.py
                -p ${MABY_FLASH_PORT}
                --bootloader=${sbl}/sbl_uart_multicore_elf.release.tiimage
                --file=${mcelf}
        WORKING_DIRECTORY ${boot}
        USES_TERMINAL
        VERBATIM
    )
    add_dependencies(am263p4-load am263p4-image)

    set(jtag ${CMAKE_BINARY_DIR}/jtag)
    set(MABY_TI_GEL_DIR ${MABY_CCS_PATH}/ccs_base/emulation/gel/AM263Px)
    set(MABY_JTAG_GEL   ${jtag}/am263p4.gel)
    configure_file(${MABY_ROOT}/BSP/am263p4/${MABY_BSP_BOARD}/jtag/am263p4.gel.in   ${MABY_JTAG_GEL} @ONLY)
    configure_file(${MABY_ROOT}/BSP/am263p4/${MABY_BSP_BOARD}/jtag/am263p4.ccxml.in ${jtag}/am263p4.ccxml @ONLY)

    set(loads)
    foreach(prog ${progs})
        list(APPEND loads ${MABY_BSP_JTAG_CORE_${MABY_BSP_CORE_${prog}}}=$<TARGET_FILE:${prog}>)
    endforeach()

    add_custom_target(am263p4-jtag
        COMMAND ${MABY_CCS_PATH}/scripting/run.sh ${MABY_ROOT}/BSP/am263p4/${MABY_BSP_BOARD}/jtag/load.js ${jtag}/am263p4.ccxml ${loads}
        USES_TERMINAL
        VERBATIM
    )
    add_dependencies(am263p4-jtag ${progs})

    if(TARGET model)
        target_compile_definitions(model PRIVATE MABY_IMAGE_TAG="${MABY_IMAGE_TAG}")
    endif()

    set(bootinfo_py ${MABY_ROOT}/BSP/am263p4/${MABY_BSP_BOARD}/jtag/bootinfo.py)
    foreach(region a b)
        string(TOUPPER ${region} region_upper)
        set(bootinfo_${region} ${CMAKE_BINARY_DIR}/bootinfo_${region}.bin)
        add_custom_command(OUTPUT ${bootinfo_${region}}
            COMMAND ${MABY_PYTHON} ${bootinfo_py} --sdk ${MCU_PLUS_SDK_PATH} --region ${region_upper} --output ${bootinfo_${region}}
            DEPENDS ${bootinfo_py}
            VERBATIM
        )
    endforeach()
    add_custom_target(am263p4-bootinfo DEPENDS ${bootinfo_a} ${bootinfo_b})

    string(TOUPPER ${MABY_BSP_BOARD} flash_board)
    set(flash ${MABY_CCS_PATH}/scripting/run.sh ${MABY_ROOT}/BSP/am263p4/${MABY_BSP_BOARD}/jtag/flash.js ${jtag}/am263p4.ccxml ${flash_board})

    add_custom_target(am263p4-jtag-flash-init
        COMMAND ${flash} write
                         ${sbl}/sbl_ospi_swap.release.tiimage@${MABY_FLASH_ADDR_SBL}
                         ${bootinfo_a}@${MABY_FLASH_ADDR_BOOTINFO}
                         ${mcelf}@${MABY_FLASH_ADDR_A}
        USES_TERMINAL
        VERBATIM
    )
    add_dependencies(am263p4-jtag-flash-init am263p4-image am263p4-bootinfo)

    foreach(region a b)
        string(TOUPPER ${region} region_upper)
        add_custom_target(am263p4-jtag-flash-${region}
            COMMAND ${flash} write ${mcelf}@${MABY_FLASH_ADDR_${region_upper}}
            USES_TERMINAL
            VERBATIM
        )
        add_dependencies(am263p4-jtag-flash-${region} am263p4-image)

        add_custom_target(am263p4-jtag-region-${region}
            COMMAND ${flash} write ${bootinfo_${region}}@${MABY_FLASH_ADDR_BOOTINFO}
            USES_TERMINAL
            VERBATIM
        )
        add_dependencies(am263p4-jtag-region-${region} am263p4-bootinfo)
    endforeach()

    add_custom_target(am263p4-jtag-update
        COMMAND ${flash} update ${mcelf} ${MABY_FLASH_ADDR_A} ${MABY_FLASH_ADDR_B}
                         ${bootinfo_a} ${bootinfo_b} ${MABY_FLASH_ADDR_BOOTINFO}
        USES_TERMINAL
        VERBATIM
    )
    add_dependencies(am263p4-jtag-update am263p4-image am263p4-bootinfo)
endfunction()

set(MABY_BSP_HELP
    "  sysconfig             regenerate the SysConfig code of all cores"
    "  sysconfig_<core>      regenerate one core (r5fss0_0, r5fss1_0, r5fss1_1)"
    "  am263p4-image         build all programs and pack them into maby.mcelf"
    "  am263p4-flash         am263p4-image, then flash bootloader + maby.mcelf via UART (UART boot mode)"
    "  am263p4-load          am263p4-image, then load maby.mcelf via UART into RAM and run it (UART boot mode, after every reset)"
    "  am263p4-jtag          build all programs, load them via JTAG (XDS110) into the cores and run them (DEVBOOT mode)"
    "  am263p4-jtag-flash-init  flash sbl_ospi_swap + bootinfo (region A) + maby.mcelf to region A via JTAG (DEVBOOT mode)"
    "  am263p4-jtag-flash-a  flash maby.mcelf to region A (${MABY_FLASH_ADDR_A}) via JTAG (DEVBOOT mode)"
    "  am263p4-jtag-flash-b  flash maby.mcelf to region B (${MABY_FLASH_ADDR_B}) via JTAG (DEVBOOT mode)"
    "  am263p4-jtag-region-a boot region A on next reset (writes bootinfo via JTAG, DEVBOOT mode)"
    "  am263p4-jtag-region-b boot region B on next reset (writes bootinfo via JTAG, DEVBOOT mode)"
    "  am263p4-jtag-update   flash maby.mcelf to the inactive region, select it and reset (OSPI mode, image running)"
    " "
    "Options (-D<name>=<value> when configuring), current value:"
    "  MCU_PLUS_SDK_PATH     ${MCU_PLUS_SDK_PATH}"
    "  TI_CGT_PATH           ${TI_CGT_PATH}"
    "  SYSCONFIG_CLI         ${SYSCONFIG_CLI}"
    "  MABY_SYSCFG_PACKAGE   ${MABY_SYSCFG_PACKAGE}"
    "  MABY_SDK_PROFILE      ${MABY_SDK_PROFILE}"
    "  MABY_BSP_BOARD        ${MABY_BSP_BOARD}"
    "  MABY_SDK_BOARD        ${MABY_SDK_BOARD}"
    "  MABY_FLASH_PORT       ${MABY_FLASH_PORT}"
    "  MABY_PYTHON           ${MABY_PYTHON}"
    "  MABY_CCS_PATH         ${MABY_CCS_PATH}"
    "  MABY_IMAGE_TAG        ${MABY_IMAGE_TAG}"
    " "
    "Cores: model -> ${MABY_BSP_CORE_model}, can -> ${MABY_BSP_CORE_can}, eth -> ${MABY_BSP_CORE_eth}"
)
