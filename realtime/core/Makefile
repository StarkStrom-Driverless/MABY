TGTSYS ?= linux
MDL    ?= model

MABY_ROOT := $(abspath ..)
CORE_DIR  := $(abspath .)
BUILD_DIR := $(CORE_DIR)/build
OBJ_DIR   := $(BUILD_DIR)/$(TGTSYS)/obj
RTW_DIR   := $(BUILD_DIR)/$(MDL)_ert_rtw

ifeq ($(wildcard $(MABY_ROOT)/driver/_build/$(TGTSYS).mk),)
$(error Unknown TGTSYS '$(TGTSYS)' (linux, am263p4))
endif

include $(MABY_ROOT)/driver/_build/$(TGTSYS).mk
include $(CORE_DIR)/platforms/$(TGTSYS)/$(TGTSYS).mk
include $(CORE_DIR)/engines/model/model.mk
include $(CORE_DIR)/engines/can/can.mk
include $(CORE_DIR)/engines/eth/eth.mk

APPS := model can_decode

NEED_MODEL := $(if $(MAKECMDGOALS),$(filter-out can_decode clean run,$(MAKECMDGOALS)),yes)

SRC_SIMULINK := $(wildcard $(MABY_ROOT)/simulink/*/sl_*.c)
SRC_RTW      := $(filter-out %/ert_main.c,$(wildcard $(RTW_DIR)/*.c))

ifneq ($(NEED_MODEL),)
ifeq ($(SRC_RTW),)
$(error No generated model code in $(RTW_DIR) -> run model_build('$(MDL)') in MATLAB first)
endif
MATLAB_ROOT ?= $(strip $(shell sed -n 's/^MATLAB_ROOT *= *//p' $(RTW_DIR)/$(MDL).mk))
endif

INCLUDES := $(INC_DRIVER)
INCLUDES += $(INC_ENGINE_MODEL) $(INC_ENGINE_CAN) $(INC_ENGINE_ETH)
INCLUDES += -I$(MATLAB_ROOT)/simulink/include
INCLUDES += $(addprefix -I,$(wildcard $(MABY_ROOT)/simulink/*/)) -I$(RTW_DIR)
INCLUDES += -DMABY_RTW_HEADER='"$(RTW_DIR)/$(MDL).h"'

SRC_MODEL_ALL := $(SRC_MODEL) $(SRC_DRIVER) $(SRC_SIMULINK) $(SRC_RTW) $(SRC_ENGINE_MODEL)
SRC_CAN_ALL   := $(SRC_CAN_DECODE) $(SRC_DRIVER) $(SRC_ENGINE_CAN)

objs = $(patsubst %.c,$(OBJ_DIR)%.o,$(abspath $1))

OBJ_MODEL := $(call objs,$(SRC_MODEL_ALL))
OBJ_CAN   := $(call objs,$(SRC_CAN_ALL))

BIN_DIR       := $(BUILD_DIR)/$(TGTSYS)
BIN_MODEL     := $(BIN_DIR)/$(MDL)$(TARGET_EXT)
BIN_CAN       := $(BIN_DIR)/can_decode$(TARGET_EXT)
RUN_APP       := $(firstword $(filter $(APPS),$(MAKECMDGOALS)))

.PHONY: all run clean $(APPS)
.DEFAULT_GOAL := all

all: $(APPS)

model: $(BIN_MODEL)

can_decode: $(BIN_CAN)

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
	@test -n "$(RUN_APP)" || { echo "usage: make run model | make run can_decode"; exit 1; }
	$(BIN_DIR)/$(if $(filter model,$(RUN_APP)),$(MDL),$(RUN_APP))$(TARGET_EXT)

ifneq ($(filter run,$(MAKECMDGOALS)),)
run: $(RUN_APP)
endif

clean:
	rm -rf $(BUILD_DIR)/$(TGTSYS)

-include $(OBJ_MODEL:.o=.d) $(OBJ_CAN:.o=.d)
