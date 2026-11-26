file(GLOB MABY_ETH_GEN_SOURCES CONFIGURE_DEPENDS ${MABY_ROOT}/_BUILD/gen/eth/*.c)

set(MABY_CORE_ETH_SOURCES
    ${MABY_ROOT}/CORE/eth/main_eth.c
    ${MABY_ROOT}/CORE/eth/eth.c
    ${MABY_ROOT}/CORE/eth/eth_srv.c
    ${MABY_ROOT}/CORE/eth/eth_clt.c
    ${MABY_ETH_GEN_SOURCES}
)

set(MABY_CORE_ETH_INCLUDES 
    ${MABY_ROOT}/CORE/eth/_build/include
    ${MABY_ROOT}/_BUILD/gen/eth
)
