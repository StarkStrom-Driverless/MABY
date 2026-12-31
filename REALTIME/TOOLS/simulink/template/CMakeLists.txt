cmake_minimum_required(VERSION 3.20)

set(MABY_STACK "" CACHE PATH "REALTIME folder of the MABY stack, empty: cfg.maby from maby.m")

set(MABY_STACK_DIR "${MABY_STACK}")
if(NOT MABY_STACK_DIR)
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/maby.m)
    file(STRINGS ${CMAKE_CURRENT_SOURCE_DIR}/maby.m MABY_STACK_LINE REGEX "^ *cfg\\.maby *= *'[^']+'")
    string(REGEX REPLACE "^ *cfg\\.maby *= *'([^']+)'.*$" "\\1" MABY_STACK_DIR "${MABY_STACK_LINE}")
    string(REGEX REPLACE "^~" "$ENV{HOME}" MABY_STACK_DIR "${MABY_STACK_DIR}")
endif()
if(NOT EXISTS "${MABY_STACK_DIR}/APP/_build/setup.cmake")
    message(FATAL_ERROR "MABY stack not found in '${MABY_STACK_DIR}' -> set cfg.maby in maby.m or -DMABY_STACK=<MABY>/REALTIME")
endif()

include(${MABY_STACK_DIR}/APP/_build/setup.cmake)

project(maby C)

include(${MABY_ROOT}/APP/_build/stack.cmake)
