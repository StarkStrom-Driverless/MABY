include(${MABY_ROOT}/BSP/_build/sources.cmake)
include(${MABY_ROOT}/PLAT/_build/sources.cmake)
include(${MABY_ROOT}/COMMON/maby_common/_build/sources.cmake)
include(${MABY_ROOT}/COMMON/simulink/_build/sources.cmake)
include(${MABY_ROOT}/COMMON/shm_orga/_build/sources.cmake)
include(${MABY_ROOT}/COMMON/maby_perf_mon/_build/sources.cmake)
include(${MABY_ROOT}/CORE/can/_build/sources.cmake)
include(${MABY_ROOT}/CORE/model/_build/sources.cmake)
include(${MABY_ROOT}/COMMON/maby_ring/_build/sources.cmake)
include(${MABY_ROOT}/COMMON/maby_can/_build/sources.cmake)
include(${MABY_ROOT}/COMMON/maby_canfd/_build/sources.cmake)
include(${MABY_ROOT}/COMMON/maby_xcp/_build/sources.cmake)

# ---- can ---------------------------------------------------------------
add_executable(can
    ${MABY_ROOT}/APP/can/main.c
    ${MABY_BSP_SOURCES}
    ${MABY_PLAT_SOURCES}
    ${MABY_COMMON_SOURCES}
    ${MABY_COMMON_SHM_SOURCES}
    ${MABY_COMMON_PERF_MON_SOURCES}
    ${MABY_CORE_CAN_SOURCES}
    ${MABY_COMMON_RING_SOURCES}
)
target_include_directories(can PRIVATE
    ${MABY_ROOT}/APP/_build/include
    ${MABY_BSP_INCLUDES} 
    ${MABY_PLAT_INCLUDES} 
    ${MABY_COMMON_INCLUDES} 
    ${MABY_COMMON_SHM_INCLUDES} 
    ${MABY_COMMON_PERF_MON_INCLUDES} 
    ${MABY_CORE_CAN_INCLUDES}
    ${MABY_COMMON_RING_INCLUDES}
)
target_link_libraries(can PRIVATE ${MABY_LINK_LIBRARIES})

# ---- model -------------------------------------------------------------
if(MABY_MODEL_AVAILABLE)
    add_executable(model
        ${MABY_ROOT}/APP/model/main.c
        ${MABY_BSP_SOURCES}
        ${MABY_PLAT_SOURCES}
        ${MABY_COMMON_SOURCES}
        ${MABY_COMMON_SHM_SOURCES}
        ${MABY_COMMON_PERF_MON_SOURCES}
        ${MABY_SL_SOURCES}
        ${MABY_CORE_MODEL_SOURCES}
        ${MABY_COMMON_RING_SOURCES}
        ${MABY_COMMON_CAN_SOURCES}
        ${MABY_COMMON_CANFD_SOURCES}
        ${MABY_COMMON_XCP_SOURCES}
    )
    set_target_properties(model PROPERTIES OUTPUT_NAME ${MDL})
    target_include_directories(model PRIVATE
        ${MABY_ROOT}/APP/_build/include
        ${MABY_BSP_INCLUDES} 
        ${MABY_PLAT_INCLUDES} 
        ${MABY_COMMON_INCLUDES} 
        ${MABY_COMMON_SHM_INCLUDES} 
        ${MABY_COMMON_PERF_MON_INCLUDES} 
        ${MABY_COMMON_RING_INCLUDES} 
        ${MABY_COMMON_CAN_INCLUDES}
        ${MABY_COMMON_CANFD_INCLUDES}
        ${MABY_COMMON_XCP_INCLUDES}
        ${MABY_SL_INCLUDES} 
        ${MABY_CORE_MODEL_INCLUDES}
    )
    target_link_libraries(model PRIVATE ${MABY_LINK_LIBRARIES})
endif()
