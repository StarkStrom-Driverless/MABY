# TODO: TI Arm Clang toolchain (MCU+ SDK) and linker script
include $(MABY_ROOT)/BSP/common.mk

CC         := tiarmclang
CFLAGS     := -O2 -Wall -mcpu=cortex-r5 -DMODEL=$(MDL) -DMABY_PLATFORM_AM263P4
LDFLAGS    :=
LDLIBS     :=
TARGET_EXT := .out

SRC_BSP += $(BSP_DIR)/am263p4/bsp/maby_bsp.c
SRC_BSP += $(BSP_DIR)/am263p4/input/maby_input.c
SRC_BSP += $(BSP_DIR)/am263p4/output/maby_output.c
