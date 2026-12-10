set(MABY_COMMON_INFO_GEN_DIR ${CMAKE_BINARY_DIR}/gen/maby_info)
set(MABY_COMMON_INFO_DATE_H ${MABY_COMMON_INFO_GEN_DIR}/maby_info_date.h)

set(MABY_COMMON_INFO_INCLUDES
    ${MABY_ROOT}/COMMON/maby_info/_build/include
    ${MABY_COMMON_INFO_GEN_DIR}
)

set(MABY_COMMON_INFO_SOURCES
    ${MABY_ROOT}/COMMON/maby_info/maby_info.c
)

if(NOT TARGET maby_info_date)
    add_custom_target(maby_info_date
        COMMAND ${CMAKE_COMMAND} -DOUT=${MABY_COMMON_INFO_DATE_H} -P ${MABY_ROOT}/COMMON/maby_info/_build/compile_date.cmake
        BYPRODUCTS ${MABY_COMMON_INFO_DATE_H}
        COMMENT "Update compile date"
        VERBATIM
    )
endif()
