# TODO: TI Arm Clang toolchain (MCU+ SDK) and linker script
CC         := tiarmclang
CFLAGS     := -O2 -Wall -mcpu=cortex-r5 -DMODEL=$(MDL)
LDFLAGS    :=
LDLIBS     :=
TARGET_BIN := $(MDL).out

SRC_TARGET += $(CORE_DIR)/platforms/am263p4/main.c
