CC         := gcc
CFLAGS     := -O2 -Wall -I$(CORE_DIR)/platforms/linux -DMODEL=$(MDL)
LDFLAGS    :=
LDLIBS     := -lm -lpthread
TARGET_EXT :=

SRC_MODEL      += $(CORE_DIR)/platforms/linux/model.c
SRC_CAN_DECODE += $(CORE_DIR)/platforms/linux/can_decode.c
