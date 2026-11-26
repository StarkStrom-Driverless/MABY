cmake_minimum_required(VERSION 3.20)

set(TGTSYS "linux" CACHE STRING "Target system (linux, am263p4)")
set(MDL    "model" CACHE STRING "Simulink model name")

set(TGTSYS_FILE ${CMAKE_CURRENT_SOURCE_DIR}/BSP/_build/tgtsys/tgtsys_${TGTSYS}.cmake)
if(NOT EXISTS ${TGTSYS_FILE})
    message(FATAL_ERROR "Unknown TGTSYS '${TGTSYS}' (no ${TGTSYS_FILE})")
endif()

include(${TGTSYS_FILE})

project(maby C)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
file(CREATE_LINK ${CMAKE_BINARY_DIR}/compile_commands.json ${CMAKE_CURRENT_SOURCE_DIR}/compile_commands.json SYMBOLIC)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})
add_compile_definitions(${MABY_COMPILE_DEFINITIONS})

string(TOUPPER ${TGTSYS} TGTSYS_UPPER)
add_compile_definitions(TGTSYS_${TGTSYS_UPPER})   # waehlt tgtsys_<TGTSYS>.h in APP/_build/include/tgtsys_config.h

set(MABY_ROOT ${CMAKE_CURRENT_SOURCE_DIR})
set(MABY_RTW_DIR ${MABY_ROOT}/_BUILD/${MDL}_ert_rtw)

add_subdirectory(APP/_build)
