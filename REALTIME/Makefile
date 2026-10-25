TGTSYS ?= linux
MDL    ?= model

MABY_ROOT  := $(abspath .)
APP_DIR    := $(MABY_ROOT)/APP
BSP_DIR    := $(MABY_ROOT)/BSP
COMMON_DIR := $(MABY_ROOT)/COMMON
CORE_DIR   := $(MABY_ROOT)/CORE

BUILD_DIR := $(MABY_ROOT)/_BUILD
OBJ_DIR   := $(BUILD_DIR)/$(TGTSYS)/obj
RTW_DIR   := $(BUILD_DIR)/$(MDL)_ert_rtw

ifeq ($(wildcard $(BSP_DIR)/$(TGTSYS)/$(TGTSYS).mk),)
$(error Unknown TGTSYS '$(TGTSYS)' (linux, am263p4))
endif

include $(BSP_DIR)/$(TGTSYS)/$(TGTSYS).mk
include $(CORE_DIR)/model/model.mk
include $(CORE_DIR)/can/can.mk
include $(CORE_DIR)/eth/eth.mk

APPS := model can

NEED_MODEL := $(if $(MAKECMDGOALS),$(filter-out can clean run,$(MAKECMDGOALS)),yes)

SRC_SIMULINK := $(wildcard $(COMMON_DIR)/simulink/*/sl_*.c)
SRC_RTW      := $(filter-out %/ert_main.c,$(wildcard $(RTW_DIR)/*.c))

ifneq ($(NEED_MODEL),)
ifeq ($(SRC_RTW),)
$(error No generated model code in $(RTW_DIR) -> run model_build('$(MDL)') in MATLAB first)
endif
MATLAB_ROOT ?= $(strip $(shell sed -n 's/^MATLAB_ROOT *= *//p' $(RTW_DIR)/$(MDL).mk))
endif

INCLUDES := $(INC_BSP)
INCLUDES += $(INC_CORE_MODEL) $(INC_CORE_CAN) $(INC_CORE_ETH)
INCLUDES += -I$(MATLAB_ROOT)/simulink/include
INCLUDES += $(addprefix -I,$(wildcard $(COMMON_DIR)/simulink/*/)) -I$(RTW_DIR)
INCLUDES += -DMABY_RTW_HEADER='"$(RTW_DIR)/$(MDL).h"'

SRC_APP_MODEL := $(APP_DIR)/model/main.c
SRC_APP_CAN   := $(APP_DIR)/can/main.c

SRC_MODEL_ALL := $(SRC_APP_MODEL) $(SRC_BSP) $(SRC_SIMULINK) $(SRC_RTW) $(SRC_CORE_MODEL)
SRC_CAN_ALL   := $(SRC_APP_CAN) $(SRC_BSP) $(SRC_CORE_CAN)

objs = $(patsubst %.c,$(OBJ_DIR)%.o,$(abspath $1))

OBJ_MODEL := $(call objs,$(SRC_MODEL_ALL))
OBJ_CAN   := $(call objs,$(SRC_CAN_ALL))

BIN_DIR       := $(BUILD_DIR)/$(TGTSYS)
BIN_MODEL     := $(BIN_DIR)/$(MDL)$(TARGET_EXT)
BIN_CAN       := $(BIN_DIR)/can$(TARGET_EXT)
RUN_APP       := $(firstword $(filter $(APPS),$(MAKECMDGOALS)))

.PHONY: all run clean $(APPS)
.DEFAULT_GOAL := all

all: $(APPS)

model: $(BIN_MODEL)

can: $(BIN_CAN)

$(BIN_MODEL): $(OBJ_MODEL)
	@mkdir -p $(@D)
	$(CC) $(LDFLAGS) $^ -o $@ $(LDLIBS)

$(BIN_CAN): $(OBJ_CAN)
	@mkdir -p $(@D)
	$(CC) $(LDFLAGS) $^ -o $@ $(LDLIBS)

$(OBJ_DIR)/%.o: /%.c
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) $(INCLUDES) -MMD -MP -c $< -o $@

run:
	@test -n "$(RUN_APP)" || { echo "usage: make run model | make run can"; exit 1; }
	$(BIN_DIR)/$(if $(filter model,$(RUN_APP)),$(MDL),$(RUN_APP))$(TARGET_EXT)

ifneq ($(filter run,$(MAKECMDGOALS)),)
run: $(RUN_APP)
endif

clean:
	rm -rf $(BUILD_DIR)/$(TGTSYS)

-include $(OBJ_MODEL:.o=.d) $(OBJ_CAN:.o=.d)
