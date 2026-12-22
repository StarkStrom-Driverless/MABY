include(${CMAKE_CURRENT_LIST_DIR}/bsp/bsp_${TGTSYS}.cmake)

set(MABY_BSP_INCLUDES
    ${MABY_ROOT}/BSP/_build/include
    ${MABY_BSP_TGTCFG_INCLUDE}
)
