BSP_DIR ?= $(MABY_ROOT)/BSP

INC_BSP += -I$(BSP_DIR)/include

INC_BSP += -I$(BSP_DIR)/common
INC_BSP += -I$(BSP_DIR)/common/io
INC_BSP += -I$(BSP_DIR)/common/makros
INC_BSP += -I$(BSP_DIR)/common/ipc
INC_BSP += -I$(BSP_DIR)/common/print
INC_BSP += -I$(BSP_DIR)/common/assert

SRC_BSP += $(BSP_DIR)/common/io/maby_common_io.c
