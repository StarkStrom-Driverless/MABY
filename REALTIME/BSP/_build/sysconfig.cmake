set(MABY_SYSCFG_PART    AM263P4 CACHE STRING "SysConfig part")
set(MABY_SYSCFG_PACKAGE ZCZ_C   CACHE STRING "SysConfig package (ZCZ_C, ZCZ_S, ...)")
set(MABY_SYSCFG_DEVICE  AM263Px CACHE STRING "SysConfig device (folder of the pin data)")

set(MABY_SYSCFG_FILES
    ti_drivers_config.c
    ti_drivers_open_close.c
    ti_board_config.c
    ti_board_open_close.c
    ti_dpl_config.c
    ti_pinmux_config.c
    ti_power_clock_config.c
)

set(MABY_SYSCFG_DIR  ${CMAKE_BINARY_DIR}/syscfg/${MABY_BSP_BOARD})
set(MABY_SYSCFG_PINS ${MABY_GEN_DIR}/pins/${MDL}.json)

set(MABY_SYSCFG_CORES)

function(maby_add_sysconfig core)
    set(files ${MABY_SYSCFG_FILES} ${ARGN})
    set(out ${MABY_SYSCFG_DIR}/${core})

    list(TRANSFORM files PREPEND ${out}/ OUTPUT_VARIABLE sources)
    set_source_files_properties(${sources} PROPERTIES GENERATED TRUE)

    set(MABY_SYSCFG_CORES ${MABY_SYSCFG_CORES} ${core} PARENT_SCOPE)
    set(MABY_SYSCFG_SOURCES_${core}  ${sources} PARENT_SCOPE)
    set(MABY_SYSCFG_INCLUDES_${core} ${out}     PARENT_SCOPE)
endfunction()

function(maby_add_sysconfig_targets model_core)
    set(sources)
    foreach(core ${MABY_SYSCFG_CORES})
        list(APPEND sources ${MABY_SYSCFG_SOURCES_${core}})
    endforeach()

    get_filename_component(syscfg_dir ${SYSCONFIG_CLI} DIRECTORY)
    set(device_data ${syscfg_dir}/dist/deviceData/${MABY_SYSCFG_DEVICE}/${MABY_SYSCFG_DEVICE}.json)

    set(cmd ${MABY_PYTHON} ${MABY_ROOT}/BSP/_build/gen_syscfg.py
        --cli        ${SYSCONFIG_CLI}
        --product    ${MCU_PLUS_SDK_PATH}/.metadata/product.json
        --device-data ${device_data}
        --part       ${MABY_SYSCFG_PART}
        --package    ${MABY_SYSCFG_PACKAGE}
        --board      ${MABY_ROOT}/BSP/am263p4/${MABY_BSP_BOARD}
        --cores      ${MABY_SYSCFG_CORES}
        --model-core ${model_core}
        --model-code ${MABY_RTW_DIR}
        --pins       ${MABY_SYSCFG_PINS}
        --output     ${MABY_SYSCFG_DIR}
    )

    add_custom_target(sysconfig_auto
        COMMAND ${cmd}
        BYPRODUCTS ${sources}
        COMMENT "SysConfig check (board ${MABY_BSP_BOARD})"
        VERBATIM
    )

    add_custom_target(sysconfig COMMAND ${cmd} --force VERBATIM)
    foreach(core ${MABY_SYSCFG_CORES})
        add_custom_target(sysconfig_${core})
        add_dependencies(sysconfig_${core} sysconfig)
    endforeach()
endfunction()
