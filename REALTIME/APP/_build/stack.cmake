set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
file(CREATE_LINK ${CMAKE_BINARY_DIR}/compile_commands.json ${MABY_ROOT}/compile_commands.json SYMBOLIC)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})
add_compile_definitions(${MABY_COMPILE_DEFINITIONS})

string(TOUPPER ${TGTSYS} TGTSYS_UPPER)
add_compile_definitions(TGTSYS_${TGTSYS_UPPER})

include(${MABY_ROOT}/BSP/_build/board.cmake)

add_subdirectory(${MABY_ROOT}/APP/_build ${CMAKE_BINARY_DIR}/APP/_build)
