CC         := gcc
CFLAGS     := -O2 -Wall -I$(CORE_DIR)/platforms/linux -DMODEL=$(MDL)
LDFLAGS    :=
LDLIBS     := -lm -lpthread
TARGET_BIN := $(MDL)

SRC_TARGET += $(CORE_DIR)/platforms/linux/main.c
