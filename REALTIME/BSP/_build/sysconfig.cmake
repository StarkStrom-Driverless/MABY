set(MABY_SYSCFG_PART    AM263P4 CACHE STRING "SysConfig part")
set(MABY_SYSCFG_PACKAGE ZCZ_C   CACHE STRING "SysConfig package (ZCZ_C, ZCZ_S, ...)")

set(MABY_SYSCFG_FILES
    ti_drivers_config.c
    ti_drivers_open_close.c
    ti_board_config.c
    ti_board_open_close.c
    ti_dpl_config.c
    ti_pinmux_config.c
    ti_power_clock_config.c
)

set(MABY_SYSCFG_DIR  ${CMAKE_BINARY_DIR}/syscfg)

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

function(maby_add_sysconfig_targets)
    set(sources)
    set(inputs)
    set(stamp ${MABY_SYSCFG_DIR}/sysconfig.stamp)
    set(cmd ${SYSCONFIG_CLI}
        --product ${MCU_PLUS_SDK_PATH}/.metadata/product.json
        --part    ${MABY_SYSCFG_PART}
        --package ${MABY_SYSCFG_PACKAGE}
    )
    foreach(core ${MABY_SYSCFG_CORES})
        set(src ${MABY_ROOT}/BSP/am263p4/${MABY_BSP_BOARD}/${core}/${core}.syscfg)
        string(REPLACE "_" "-" context ${core})
        list(APPEND inputs ${src})
        list(APPEND sources ${MABY_SYSCFG_SOURCES_${core}})
        list(APPEND cmd --script ${src} --context ${context} --output ${MABY_SYSCFG_DIR}/${core})
    endforeach()

    add_custom_command(OUTPUT ${stamp}
        COMMAND ${cmd}
        COMMAND ${CMAKE_COMMAND} -E touch ${stamp}
        BYPRODUCTS ${sources}
        DEPENDS ${inputs}
        COMMENT "SysConfig (board ${MABY_BSP_BOARD})"
        VERBATIM
    )
    add_custom_target(sysconfig_auto DEPENDS ${stamp})

    add_custom_target(sysconfig
        COMMAND ${cmd}
        COMMAND ${CMAKE_COMMAND} -E touch ${stamp}
        COMMENT "SysConfig (board ${MABY_BSP_BOARD})"
        VERBATIM
    )
    foreach(core ${MABY_SYSCFG_CORES})
        add_custom_target(sysconfig_${core})
        add_dependencies(sysconfig_${core} sysconfig)
    endforeach()
endfunction()
