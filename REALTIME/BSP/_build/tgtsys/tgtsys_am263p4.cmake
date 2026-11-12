set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR arm)

set(TI_CGT_PATH       /opt/ti/ti-cgt-armllvm_4.0.4.LTS             CACHE PATH     "TI Arm Clang toolchain")
set(MCU_PLUS_SDK_PATH /opt/ti/mcu_plus_sdk_am263px_26_01_00_08     CACHE PATH     "MCU+ SDK AM263Px")
set(SYSCONFIG_CLI     /opt/ti/sysconfig_1.28.2/sysconfig_cli.sh    CACHE FILEPATH "SysConfig CLI")

set(CMAKE_C_COMPILER ${TI_CGT_PATH}/bin/tiarmclang)
set(CMAKE_C_FLAGS_INIT "-O2 -g -Wall -mcpu=cortex-r5 -mfloat-abi=hard -mfpu=vfpv3-d16 -mthumb")
set(CMAKE_EXECUTABLE_SUFFIX_C ".out")
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

set(MABY_COMPILE_DEFINITIONS MABY_PLATFORM_AM263P4 SOC_AM263PX OS_FREERTOS)
set(MABY_LINK_LIBRARIES)
set(MABY_PLAT freertos)
