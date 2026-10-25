include $(MABY_ROOT)/BSP/common.mk

CC         := gcc
CFLAGS     := -O2 -Wall -DMODEL=$(MDL) -DMABY_PLATFORM_LINUX
LDFLAGS    :=
LDLIBS     := -lm -lpthread
TARGET_EXT :=

SRC_BSP += $(BSP_DIR)/linux/bsp/maby_bsp.c
SRC_BSP += $(BSP_DIR)/linux/mem/maby_mem.c
SRC_BSP += $(BSP_DIR)/linux/sem/maby_sem.c
SRC_BSP += $(BSP_DIR)/linux/thread/maby_thread.c
SRC_BSP += $(BSP_DIR)/linux/ipc/maby_ipc.c
SRC_BSP += $(BSP_DIR)/linux/shm/maby_shm.c
SRC_BSP += $(BSP_DIR)/linux/isr/maby_isr.c
SRC_BSP += $(BSP_DIR)/linux/can/maby_can.c

SRC_BSP += $(BSP_DIR)/linux/input/maby_input.c
SRC_BSP += $(BSP_DIR)/linux/output/maby_output.c
SRC_BSP += $(BSP_DIR)/linux/adc/maby_adc.c
SRC_BSP += $(BSP_DIR)/linux/pwm/maby_pwm.c

SRC_BSP += $(BSP_DIR)/common/print/linux/maby_print.c
SRC_BSP += $(BSP_DIR)/common/assert/linux/maby_assert.c
