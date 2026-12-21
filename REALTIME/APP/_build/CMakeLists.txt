include(${MABY_ROOT}/BSP/_build/sources.cmake)
include(${MABY_ROOT}/PLAT/_build/sources.cmake)
include(${MABY_ROOT}/COMMON/maby_common/_build/sources.cmake)
include(${MABY_ROOT}/COMMON/simulink/_build/sources.cmake)
include(${MABY_ROOT}/COMMON/shm_orga/_build/sources.cmake)
include(${MABY_ROOT}/COMMON/maby_perf_mon/_build/sources.cmake)
include(${MABY_ROOT}/COMMON/maby_info/_build/sources.cmake)
include(${MABY_ROOT}/CORE/can/_build/sources.cmake)
include(${MABY_ROOT}/CORE/model/_build/sources.cmake)
include(${MABY_ROOT}/CORE/eth/_build/sources.cmake)
include(${MABY_ROOT}/COMMON/maby_ring/_build/sources.cmake)
include(${MABY_ROOT}/COMMON/nanopb/_build/sources.cmake)
include(${MABY_ROOT}/COMMON/maby_can/_build/sources.cmake)
include(${MABY_ROOT}/COMMON/maby_canfd/_build/sources.cmake)
include(${MABY_ROOT}/COMMON/maby_xcp/_build/sources.cmake)
include(${MABY_ROOT}/COMMON/maby_boot/_build/sources.cmake)
include(${MABY_ROOT}/COMMON/maby_cli/_build/sources.cmake)

# ---- maby (can + eth + model in einem Prozess) -------------------------
if(EXISTS ${MABY_ROOT}/APP/${TGTSYS}/maby/main.c)
    set(MABY_SINGLE_EXE TRUE)
else()
    set(MABY_SINGLE_EXE FALSE)
endif()

if(MABY_SINGLE_EXE)
    if(MABY_MODEL_AVAILABLE)
        add_executable(maby
            ${MABY_ROOT}/APP/${TGTSYS}/maby/main.c
            ${MABY_BSP_SOURCES_model}
            ${MABY_PLAT_SOURCES}
            ${MABY_PLAT_NET_SOURCES}
            ${MABY_COMMON_SOURCES}
            ${MABY_COMMON_SHM_SOURCES}
            ${MABY_COMMON_PERF_MON_SOURCES}
            ${MABY_COMMON_INFO_SOURCES}
            ${MABY_COMMON_RING_SOURCES}
            ${MABY_COMMON_NANOPB_SOURCES}
            ${MABY_COMMON_CAN_SOURCES}
            ${MABY_COMMON_CANFD_SOURCES}
            ${MABY_COMMON_XCP_SOURCES}
            ${MABY_COMMON_BOOT_SOURCES}
            ${MABY_COMMON_CLI_SOURCES}
            ${MABY_SL_SOURCES}
            ${MABY_CORE_CAN_SOURCES}
            ${MABY_CORE_ETH_SOURCES}
            ${MABY_CORE_MODEL_SOURCES}
        )
        target_include_directories(maby PRIVATE
            ${MABY_ROOT}/APP/_build/include
            ${MABY_BSP_INCLUDES}
            ${MABY_BSP_INCLUDES_model}
            ${MABY_PLAT_INCLUDES}
            ${MABY_COMMON_INCLUDES}
            ${MABY_COMMON_SHM_INCLUDES}
            ${MABY_COMMON_PERF_MON_INCLUDES}
            ${MABY_COMMON_INFO_INCLUDES}
            ${MABY_COMMON_RING_INCLUDES}
            ${MABY_COMMON_NANOPB_INCLUDES}
            ${MABY_COMMON_CAN_INCLUDES}
            ${MABY_COMMON_CANFD_INCLUDES}
            ${MABY_COMMON_XCP_INCLUDES}
            ${MABY_COMMON_BOOT_INCLUDES}
            ${MABY_COMMON_CLI_INCLUDES}
            ${MABY_SL_INCLUDES}
            ${MABY_CORE_CAN_INCLUDES}
            ${MABY_CORE_ETH_INCLUDES}
            ${MABY_CORE_MODEL_INCLUDES}
        )
        target_compile_definitions(maby PRIVATE PORTABLE_WORDSIZES)
        target_link_libraries(maby PRIVATE ${MABY_LINK_LIBRARIES} ${MABY_BSP_LINK_model})
        set_target_properties(maby PROPERTIES LINK_DEPENDS "${MABY_BSP_LINK_DEPENDS_model}")
        add_dependencies(maby maby_info_date)
    else()
        message(WARNING "'maby' skipped: needs generated model code in ${MABY_RTW_DIR}")
    endif()
else()
    # ---- can ---------------------------------------------------------------
    add_executable(can
        ${MABY_ROOT}/APP/${TGTSYS}/can/main.c
        ${MABY_BSP_SOURCES_can}
        ${MABY_PLAT_SOURCES}
        ${MABY_COMMON_SOURCES}
        ${MABY_COMMON_SHM_SOURCES}
        ${MABY_COMMON_PERF_MON_SOURCES}
        ${MABY_COMMON_INFO_SOURCES}
        ${MABY_CORE_CAN_SOURCES}
        ${MABY_COMMON_RING_SOURCES}
        ${MABY_COMMON_CLI_SOURCES}
    )
    target_include_directories(can PRIVATE
        ${MABY_ROOT}/APP/_build/include
        ${MABY_BSP_INCLUDES}
        ${MABY_BSP_INCLUDES_can}
        ${MABY_PLAT_INCLUDES}
        ${MABY_COMMON_INCLUDES}
        ${MABY_COMMON_SHM_INCLUDES}
        ${MABY_COMMON_PERF_MON_INCLUDES}
        ${MABY_COMMON_INFO_INCLUDES}
        ${MABY_CORE_CAN_INCLUDES}
        ${MABY_COMMON_RING_INCLUDES}
        ${MABY_COMMON_CLI_INCLUDES}
    )
    target_link_libraries(can PRIVATE ${MABY_LINK_LIBRARIES} ${MABY_BSP_LINK_can})
    set_target_properties(can PROPERTIES LINK_DEPENDS "${MABY_BSP_LINK_DEPENDS_can}")
    add_dependencies(can maby_info_date)

    # ---- eth ---------------------------------------------------------------
    if(EXISTS ${MABY_ROOT}/APP/${TGTSYS}/eth/main.c)
        file(GLOB MABY_APP_ETH_SOURCES CONFIGURE_DEPENDS ${MABY_ROOT}/APP/${TGTSYS}/eth/*.c)
        add_executable(eth
            ${MABY_APP_ETH_SOURCES}
            ${MABY_BSP_SOURCES_eth}
            ${MABY_PLAT_SOURCES}
            ${MABY_PLAT_NET_SOURCES}
            ${MABY_COMMON_SOURCES}
            ${MABY_COMMON_SHM_SOURCES}
            ${MABY_COMMON_PERF_MON_SOURCES}
            ${MABY_COMMON_INFO_SOURCES}
            ${MABY_COMMON_RING_SOURCES}
            ${MABY_COMMON_NANOPB_SOURCES}
            ${MABY_CORE_ETH_SOURCES}
        ${MABY_COMMON_CLI_SOURCES}
        )
        target_include_directories(eth PRIVATE
            ${MABY_ROOT}/APP/_build/include
            ${MABY_BSP_INCLUDES}
            ${MABY_BSP_INCLUDES_eth}
            ${MABY_PLAT_INCLUDES}
            ${MABY_COMMON_INCLUDES}
            ${MABY_COMMON_SHM_INCLUDES}
            ${MABY_COMMON_PERF_MON_INCLUDES}
            ${MABY_COMMON_INFO_INCLUDES}
            ${MABY_COMMON_RING_INCLUDES}
            ${MABY_COMMON_NANOPB_INCLUDES}
            ${MABY_ROOT}/_BUILD/gen/can
            ${MABY_CORE_ETH_INCLUDES}
            ${MABY_COMMON_CLI_INCLUDES}
        )
        target_link_libraries(eth PRIVATE ${MABY_LINK_LIBRARIES} ${MABY_BSP_LINK_eth})
        set_target_properties(eth PROPERTIES LINK_DEPENDS "${MABY_BSP_LINK_DEPENDS_eth}")
        add_dependencies(eth maby_info_date)
    endif()

    # ---- model -------------------------------------------------------------
    if(MABY_MODEL_AVAILABLE)
        add_executable(model
            ${MABY_ROOT}/APP/${TGTSYS}/model/main.c
            ${MABY_BSP_SOURCES_model}
            ${MABY_PLAT_SOURCES}
            ${MABY_COMMON_SOURCES}
            ${MABY_COMMON_SHM_SOURCES}
            ${MABY_COMMON_PERF_MON_SOURCES}
            ${MABY_COMMON_INFO_SOURCES}
            ${MABY_SL_SOURCES}
            ${MABY_CORE_MODEL_SOURCES}
            ${MABY_COMMON_RING_SOURCES}
            ${MABY_COMMON_CAN_SOURCES}
            ${MABY_COMMON_CANFD_SOURCES}
            ${MABY_COMMON_XCP_SOURCES}
            ${MABY_COMMON_BOOT_SOURCES}
            ${MABY_COMMON_CLI_SOURCES}
        )
        set_target_properties(model PROPERTIES OUTPUT_NAME ${MDL})
        target_include_directories(model PRIVATE
            ${MABY_ROOT}/APP/_build/include
            ${MABY_BSP_INCLUDES}
            ${MABY_BSP_INCLUDES_model}
            ${MABY_PLAT_INCLUDES}
            ${MABY_COMMON_INCLUDES} 
            ${MABY_COMMON_SHM_INCLUDES} 
            ${MABY_COMMON_PERF_MON_INCLUDES} 
            ${MABY_COMMON_INFO_INCLUDES}
            ${MABY_COMMON_RING_INCLUDES} 
            ${MABY_COMMON_CAN_INCLUDES}
            ${MABY_COMMON_CANFD_INCLUDES}
            ${MABY_COMMON_XCP_INCLUDES}
            ${MABY_COMMON_BOOT_INCLUDES}
            ${MABY_SL_INCLUDES} 
            ${MABY_CORE_MODEL_INCLUDES}
            ${MABY_COMMON_CLI_INCLUDES}
        )
        target_compile_definitions(model PRIVATE PORTABLE_WORDSIZES)
        target_link_libraries(model PRIVATE ${MABY_LINK_LIBRARIES} ${MABY_BSP_LINK_model})
        set_target_properties(model PROPERTIES LINK_DEPENDS "${MABY_BSP_LINK_DEPENDS_model}")
        add_dependencies(model maby_info_date)
    endif()
endif()

maby_bsp_add_image_targets()

set(MABY_HELP_FILE ${CMAKE_BINARY_DIR}/maby-help.txt)
string(JOIN "\n" MABY_HELP_TEXT
    "MABY ${TGTSYS} (${CMAKE_BINARY_DIR}), model ${MDL}"
    ""
    "Usage: cmake --build ${CMAKE_BINARY_DIR} [-j] [--target <target>]"
    ""
    "Targets:"
    "  all                   build all programs (default)"
    "  maby                  build can+eth+model as one program (if APP/<tgtsys>/maby/main.c exists)"
    "  can                   build can (only without APP/<tgtsys>/maby)"
    "  eth                   build eth (only without APP/<tgtsys>/maby)"
    "  model                 build model (needs generated model code)"
    "  clean                 remove objects and binaries"
    "  maby-help             this help"
    ${MABY_BSP_HELP}
    ""
)
file(WRITE ${MABY_HELP_FILE} "${MABY_HELP_TEXT}")
add_custom_target(maby-help COMMAND ${CMAKE_COMMAND} -E cat ${MABY_HELP_FILE})
