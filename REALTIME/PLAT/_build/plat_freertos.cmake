set(MABY_PLAT_SOURCES
    ${MABY_ROOT}/PLAT/freertos/mem/maby_mem.c
    ${MABY_ROOT}/PLAT/freertos/sem/maby_sem.c
    ${MABY_ROOT}/PLAT/freertos/mtx/maby_mtx.c
    ${MABY_ROOT}/PLAT/freertos/thread/maby_thread.c
    ${MABY_ROOT}/PLAT/freertos/info/maby_plat_info.c
)

set(MABY_PLAT_NET_SOURCES
    ${MABY_ROOT}/PLAT/lwip/udp/maby_udp.c
    ${MABY_ROOT}/PLAT/lwip/poll/maby_poll.c
)
