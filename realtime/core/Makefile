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

SRC_SIMULINK := $(wildcard $(MABY_ROOT)/simulink/*/sl_*.c)
SRC_RTW      := $(filter-out %/ert_main.c,$(wildcard $(RTW_DIR)/*.c))

ifeq ($(SRC_RTW),)
$(error No generated model code in $(RTW_DIR) -> run model_build('$(MDL)') in MATLAB first)
endif

MATLAB_ROOT ?= $(strip $(shell sed -n 's/^MATLAB_ROOT *= *//p' $(RTW_DIR)/$(MDL).mk))

INCLUDES := $(INC_DRIVER)
INCLUDES += -I$(MATLAB_ROOT)/simulink/include
INCLUDES += $(addprefix -I,$(wildcard $(MABY_ROOT)/simulink/*/)) -I$(RTW_DIR) -I$(CORE_DIR)/modules/model

SRC_ALL := $(SRC_TARGET) $(SRC_DRIVER) $(SRC_SIMULINK) $(SRC_RTW) $(CORE_DIR)/modules/model/maby_model.c
OBJ_ALL := $(patsubst %.c,$(OBJ_DIR)%.o,$(abspath $(SRC_ALL)))
BIN     := $(BUILD_DIR)/$(TGTSYS)/$(TARGET_BIN)

.PHONY: all run clean
.DEFAULT_GOAL := all

all: $(BIN)

$(BIN): $(OBJ_ALL)
	@mkdir -p $(@D)
	$(CC) $(LDFLAGS) $^ -o $@ $(LDLIBS)

$(OBJ_DIR)/%.o: /%.c
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) $(INCLUDES) -MMD -MP -c $< -o $@

run: all
	$(BIN)

clean:
	rm -rf $(BUILD_DIR)/$(TGTSYS)

-include $(OBJ_ALL:.o=.d)
