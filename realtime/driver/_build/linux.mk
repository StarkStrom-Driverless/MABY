include $(MABY_ROOT)/driver/_build/common.mk

SRC_DRIVER += $(MABY_ROOT)/driver/mem/linux/maby_mem.c
SRC_DRIVER += $(MABY_ROOT)/driver/sem/linux/maby_sem.c
SRC_DRIVER += $(MABY_ROOT)/driver/thread/linux/maby_thread.c
SRC_DRIVER += $(MABY_ROOT)/driver/ipc/linux/maby_ipc.c
SRC_DRIVER += $(MABY_ROOT)/driver/shm/linux/maby_shm.c

SRC_DRIVER += $(MABY_ROOT)/driver/input/linux/maby_input.c
SRC_DRIVER += $(MABY_ROOT)/driver/output/linux/maby_output.c
SRC_DRIVER += $(MABY_ROOT)/driver/adc/linux/maby_adc.c
SRC_DRIVER += $(MABY_ROOT)/driver/pwm/linux/maby_pwm.c
