set(MABY_BSP_BOARD "" CACHE STRING "Board folder below BSP/<platform>, empty: name of the build folder")
set(MABY_PROJECT_BUILD "" CACHE PATH "_BUILD folder of the project, empty: two levels above the build folder")

file(GLOB MABY_BOARDS RELATIVE ${MABY_ROOT}/BSP ${MABY_ROOT}/BSP/*/simulink ${MABY_ROOT}/BSP/*/*/simulink)
list(TRANSFORM MABY_BOARDS REPLACE "/simulink$" "")
string(JOIN ", " MABY_BOARD_NAMES ${MABY_BOARDS})

get_filename_component(MABY_BOARD_DIR ${CMAKE_BINARY_DIR} NAME)
get_filename_component(MABY_BINARY_PARENT ${CMAKE_BINARY_DIR} DIRECTORY)
get_filename_component(MABY_BINARY_TGTSYS ${MABY_BINARY_PARENT} NAME)
if(MABY_PROJECT_BUILD)
    set(MABY_PROJECT_DIR ${MABY_PROJECT_BUILD})
elseif(MABY_BINARY_TGTSYS STREQUAL TGTSYS)
    get_filename_component(MABY_PROJECT_DIR ${MABY_BINARY_PARENT} DIRECTORY)
else()
    message(FATAL_ERROR "Every board has its own build folder in the project -> cmake -S <project> "
                        "-B <project>/_BUILD/${TGTSYS}/<board> -DTGTSYS=${TGTSYS} or -DMABY_PROJECT_BUILD=<project>/_BUILD, "
                        "boards: ${MABY_BOARD_NAMES}")
endif()

if(MABY_BSP_BOARD)
    set(MABY_BOARD_SELECT ${MABY_BSP_BOARD})
    set(MABY_BOARD_SOURCE "MABY_BSP_BOARD")
else()
    set(MABY_BOARD_SELECT ${MABY_BOARD_DIR})
    set(MABY_BOARD_SOURCE "build folder")
endif()

set(MABY_BOARD)
foreach(board ${MABY_BOARDS})
    get_filename_component(name ${board} NAME)
    if(MABY_BOARD_SELECT STREQUAL board OR MABY_BOARD_SELECT STREQUAL name)
        set(MABY_BOARD ${board})
    endif()
endforeach()

if(NOT MABY_BOARD)
    message(FATAL_ERROR "Unknown board '${MABY_BOARD_SELECT}' (${MABY_BOARD_SOURCE}), available: ${MABY_BOARD_NAMES} "
                        "-> cmake -S <project> -B ${MABY_PROJECT_DIR}/${TGTSYS}/<board> or -DMABY_BSP_BOARD=<board>")
endif()
if(NOT TGTSYS STREQUAL "linux" AND NOT MABY_BOARD MATCHES "^${TGTSYS}/")
    message(FATAL_ERROR "Board '${MABY_BOARD}' (${MABY_BOARD_SOURCE}) does not belong to TGTSYS '${TGTSYS}'")
endif()

get_filename_component(MABY_BSP_BOARD ${MABY_BOARD} NAME)
if(CMAKE_BINARY_DIR STREQUAL ${MABY_PROJECT_DIR}/${TGTSYS}/${MABY_BOARD_DIR} AND NOT MABY_BOARD_DIR STREQUAL MABY_BSP_BOARD)
    message(FATAL_ERROR "MABY_BSP_BOARD selects '${MABY_BOARD}', but the build folder is ${MABY_PROJECT_DIR}/${TGTSYS}/${MABY_BOARD_DIR} "
                        "-> use ${MABY_PROJECT_DIR}/${TGTSYS}/${MABY_BSP_BOARD} or -DMABY_BSP_BOARD=")
endif()
message(STATUS "Board ${MABY_BOARD} (${MABY_BOARD_SOURCE}), project ${MABY_PROJECT_DIR}")

set(MABY_GEN_DIR ${MABY_PROJECT_DIR}/gen/${MABY_BOARD})
set(MABY_RTW_DIR ${MABY_GEN_DIR}/${MDL}_ert_rtw)

if(NOT IS_DIRECTORY ${MABY_GEN_DIR}/can)
    message(FATAL_ERROR "No generated code for board '${MABY_BOARD}' "
                        "in ${MABY_PROJECT_DIR} -> run maby --create ${MABY_BOARD} in MATLAB in the project folder first")
endif()

file(GLOB MABY_RTW_OTHER RELATIVE ${MABY_PROJECT_DIR}/gen
     ${MABY_PROJECT_DIR}/gen/*/${MDL}_ert_rtw/${MDL}.c ${MABY_PROJECT_DIR}/gen/*/*/${MDL}_ert_rtw/${MDL}.c)
if(MABY_RTW_OTHER AND NOT EXISTS ${MABY_RTW_DIR}/${MDL}.c)
    list(TRANSFORM MABY_RTW_OTHER REPLACE "/${MDL}_ert_rtw/.*$" "")
    string(JOIN ", " MABY_RTW_OTHER ${MABY_RTW_OTHER})
    message(FATAL_ERROR "Model '${MDL}' was generated for ${MABY_RTW_OTHER}, but not for '${MABY_BOARD}' (${MABY_BOARD_SOURCE}) "
                        "-> run maby --build ${MABY_BOARD} in MATLAB in the project folder")
endif()
