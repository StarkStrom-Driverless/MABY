INC_DRIVER += -I$(MABY_ROOT)/driver/sem
INC_DRIVER += -I$(MABY_ROOT)/driver/mem
INC_DRIVER += -I$(MABY_ROOT)/driver/thread
INC_DRIVER += -I$(MABY_ROOT)/driver/ipc
INC_DRIVER += -I$(MABY_ROOT)/driver/shm
INC_DRIVER += -I$(MABY_ROOT)/driver/isr
INC_DRIVER += -I$(MABY_ROOT)/driver/can

INC_DRIVER += -I$(MABY_ROOT)/driver
INC_DRIVER += -I$(MABY_ROOT)/driver/input
INC_DRIVER += -I$(MABY_ROOT)/driver/output
INC_DRIVER += -I$(MABY_ROOT)/driver/adc
INC_DRIVER += -I$(MABY_ROOT)/driver/pwm

INC_DRIVER += -I$(MABY_ROOT)/driver/_build/common
INC_DRIVER += -I$(MABY_ROOT)/driver/_build/common/io
INC_DRIVER += -I$(MABY_ROOT)/driver/_build/common/makros
INC_DRIVER += -I$(MABY_ROOT)/driver/_build/common/ipc

SRC_DRIVER += $(MABY_ROOT)/driver/_build/common/io/maby_common_io.c
INC_DRIVER += -I$(MABY_ROOT)/driver/_build/common/print
INC_DRIVER += -I$(MABY_ROOT)/driver/_build/common/assert
