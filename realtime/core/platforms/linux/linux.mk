CC         := gcc
CFLAGS     := -O2 -Wall -I$(CORE_DIR)/platforms/linux -DMODEL=$(MDL) -DMABY_PLATFORM_LINUX
LDFLAGS    :=
LDLIBS     := -lm -lpthread
TARGET_EXT :=

SRC_MODEL      += $(CORE_DIR)/platforms/linux/model/main.c
SRC_CAN_DECODE += $(CORE_DIR)/platforms/linux/can/main.c
