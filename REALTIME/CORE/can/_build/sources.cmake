file(GLOB MABY_CAN_GEN_SOURCES CONFIGURE_DEPENDS ${MABY_ROOT}/_BUILD/gen/can/*.c)

set(MABY_CORE_CAN_SOURCES
    ${MABY_ROOT}/CORE/can/main_can.c
    ${MABY_ROOT}/CORE/can/can.c
    ${MABY_ROOT}/CORE/can/can_decode.c
    ${MABY_ROOT}/CORE/can/can_encode.c
    ${MABY_CAN_GEN_SOURCES}
)

set(MABY_CORE_CAN_INCLUDES 
    ${MABY_ROOT}/CORE/can/_build/include
    ${MABY_ROOT}/_BUILD/gen/can
    ${MABY_ROOT}/_BUILD/gen/eth
)


