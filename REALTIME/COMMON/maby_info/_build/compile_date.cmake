string(TIMESTAMP date "%Y-%m-%d %H:%M:%S")
file(WRITE ${OUT}.tmp "#ifndef _MABY_INFO_DATE_H_\n#define _MABY_INFO_DATE_H_\n\n#define MABY_INFO_COMPILE_DATE \"${date}\"\n\n#endif\n")
execute_process(COMMAND ${CMAKE_COMMAND} -E copy_if_different ${OUT}.tmp ${OUT})
file(REMOVE ${OUT}.tmp)
