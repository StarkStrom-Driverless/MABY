# TODO: TI Arm Clang toolchain (MCU+ SDK) and linker script
CC         := tiarmclang
CFLAGS     := -O2 -Wall -mcpu=cortex-r5 -DMODEL=$(MDL) -DMABY_PLATFORM_AM263P4
LDFLAGS    :=
LDLIBS     :=
TARGET_EXT := .out

SRC_MODEL      += $(CORE_DIR)/platforms/am263p4/model/main.c
SRC_CAN_DECODE += $(CORE_DIR)/platforms/am263p4/can/main.c
