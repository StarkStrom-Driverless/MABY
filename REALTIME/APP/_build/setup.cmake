set(TGTSYS "linux" CACHE STRING "Target system (linux, am263p4)")
set(MDL    "model" CACHE STRING "Simulink model name")

get_filename_component(MABY_ROOT ${CMAKE_CURRENT_LIST_DIR}/../.. ABSOLUTE)

set(TGTSYS_FILE ${MABY_ROOT}/BSP/_build/tgtsys/tgtsys_${TGTSYS}.cmake)
if(NOT EXISTS ${TGTSYS_FILE})
    message(FATAL_ERROR "Unknown TGTSYS '${TGTSYS}' (no ${TGTSYS_FILE})")
endif()

include(${TGTSYS_FILE})
