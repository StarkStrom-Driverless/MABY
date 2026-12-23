file(GLOB MABY_RTW_SOURCES CONFIGURE_DEPENDS ${MABY_RTW_DIR}/*.c)
list(FILTER MABY_RTW_SOURCES EXCLUDE REGEX "/ert_main\\.c$")

file(GLOB MABY_CAN_GEN_SOURCES CONFIGURE_DEPENDS ${MABY_GEN_DIR}/can/*.c)

set(MABY_MODEL_AVAILABLE FALSE)
if(MABY_RTW_SOURCES)
    set(MABY_MODEL_AVAILABLE TRUE)
    set(MABY_CORE_MODEL_SOURCES 
        ${MABY_ROOT}/CORE/model/main_model.c
        ${MABY_ROOT}/CORE/model/model.c 
        
        ${MABY_CAN_GEN_SOURCES}

        ${MABY_RTW_SOURCES}
    )

    set(MABY_CORE_MODEL_INCLUDES 
        ${MABY_ROOT}/CORE/model/_build/include 
        
        ${MABY_GEN_DIR}/can
        ${MABY_GEN_DIR}/eth

        ${MABY_RTW_DIR}
    )

    set_source_files_properties(${MABY_ROOT}/CORE/model/model.c PROPERTIES
        COMPILE_DEFINITIONS "MABY_RTW_HEADER=\"${MABY_RTW_DIR}/${MDL}.h\"")
else()
    message(WARNING "No generated model code in ${MABY_RTW_DIR} -> 'model' skipped "
                    "(run model_build('${MDL}', 'BSP/${MABY_BOARD}/simulink') in MATLAB first)")
endif()
