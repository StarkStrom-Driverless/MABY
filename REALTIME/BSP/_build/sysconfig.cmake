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

add_custom_target(sysconfig)

function(maby_add_sysconfig core)
    set(files ${MABY_SYSCFG_FILES} ${ARGN})
    string(REPLACE "_" "-" context ${core})
    set(src ${MABY_ROOT}/BSP/am263p4/${MABY_BSP_BOARD}/${core}/${core}.syscfg)
    set(out ${CMAKE_BINARY_DIR}/syscfg/${core})
    set(stamp ${out}/sysconfig.stamp)
    set(cmd ${SYSCONFIG_CLI}
        --product ${MCU_PLUS_SDK_PATH}/.metadata/product.json
        --context ${context}
        --part    ${MABY_SYSCFG_PART}
        --package ${MABY_SYSCFG_PACKAGE}
        --output  ${out}
        ${src}
    )

    if(NOT EXISTS ${stamp})
        message(STATUS "SysConfig ${core}")
        execute_process(COMMAND ${cmd} RESULT_VARIABLE rc OUTPUT_QUIET)
        if(rc)
            message(FATAL_ERROR "SysConfig failed for ${core}")
        endif()
        file(TOUCH ${stamp})
    elseif(${src} IS_NEWER_THAN ${stamp})
        message(WARNING "${core}.syscfg is newer than the generated code, run: cmake --build ${CMAKE_BINARY_DIR} --target sysconfig")
    endif()

    add_custom_target(sysconfig_${core}
        COMMAND ${cmd}
        COMMAND ${CMAKE_COMMAND} -E touch ${stamp}
        COMMENT "SysConfig ${core}"
        VERBATIM
    )
    add_dependencies(sysconfig sysconfig_${core})

    list(TRANSFORM files PREPEND ${out}/ OUTPUT_VARIABLE sources)
    set(MABY_SYSCFG_SOURCES_${core}  ${sources} PARENT_SCOPE)
    set(MABY_SYSCFG_INCLUDES_${core} ${out}     PARENT_SCOPE)
endfunction()
