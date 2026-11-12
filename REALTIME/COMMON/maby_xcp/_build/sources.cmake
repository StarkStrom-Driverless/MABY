set(MABY_COMMON_XCP_INCLUDES
    ${MABY_ROOT}/COMMON/maby_xcp/_build/include
    ${MABY_ROOT}/COMMON/maby_xcp/xcplite
)

set(MABY_COMMON_XCP_SOURCES
    ${MABY_ROOT}/COMMON/maby_xcp/maby_xcp.c
    ${MABY_ROOT}/COMMON/maby_xcp/xcplite/xcplite.c
    ${MABY_ROOT}/COMMON/maby_xcp/xcplite/xcpappl.c
    ${MABY_ROOT}/COMMON/maby_xcp/xcplite/queue64v.c
    ${MABY_ROOT}/COMMON/maby_xcp/xcplite/platform.c
)

if(MABY_PLAT STREQUAL "freertos")
    set(MABY_COMMON_XCP_PLATFORM _FREE_RTOS)
else()
    set(MABY_COMMON_XCP_PLATFORM _GNU_SOURCE)
endif()

set_source_files_properties(${MABY_COMMON_XCP_SOURCES} PROPERTIES
    COMPILE_DEFINITIONS "${MABY_COMMON_XCP_PLATFORM};XCPLIB_CFG_OVERRIDE=\"maby_xcp_cfg.h\""
)
