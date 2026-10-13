CC         := gcc
CFLAGS     := -O2 -Wall -I$(CORE_DIR)/linux -DMODEL=$(MDL)
LDFLAGS    :=
LDLIBS     := -lm -lpthread
TARGET_BIN := $(MDL)

SRC_TARGET += $(CORE_DIR)/linux/main.c
