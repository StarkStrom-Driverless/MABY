include(${CMAKE_CURRENT_LIST_DIR}/bsp/bsp_${TGTSYS}.cmake)

list(APPEND MABY_BSP_SOURCES ${MABY_ROOT}/BSP/common/io/maby_common_io.c)

set(MABY_BSP_INCLUDES
    ${MABY_ROOT}/BSP/include
    ${MABY_ROOT}/BSP/common
    ${MABY_ROOT}/BSP/common/io
    ${MABY_ROOT}/BSP/common/makros
    ${MABY_ROOT}/BSP/common/ipc
    ${MABY_ROOT}/BSP/common/print
    ${MABY_ROOT}/BSP/common/assert
)
