--stack_size=16384
--heap_size=98304
-e_vectors

__IRQ_STACK_SIZE       = 256;
__FIQ_STACK_SIZE       = 256;
__SVC_STACK_SIZE       = 4096;
__ABORT_STACK_SIZE     = 256;
__UNDEFINED_STACK_SIZE = 256;

SECTIONS
{
    .vectors : {} > R5F_VECS, palign(8)

    GROUP : {
        .text.hwi   : {} palign(8)
        .text.cache : {} palign(8)
        .text.mpu   : {} palign(8)
        .text.boot  : {} palign(8)
        .text:abort : {} palign(8)
    } > OCRAM

    GROUP : {
        .text   : {} palign(8)
        .rodata : {} palign(8)
    } > OCRAM

    GROUP : {
        .data : {} palign(8)
    } > OCRAM

    GROUP : {
        .bss : {} palign(8)
        RUN_START(__BSS_START)
        RUN_END(__BSS_END)
        .sysmem : {} palign(8)
        .stack  : {} palign(8)
    } > OCRAM

    GROUP : {
        .irqstack       : { . = . + __IRQ_STACK_SIZE; }       align(8)
        RUN_START(__IRQ_STACK_START)
        RUN_END(__IRQ_STACK_END)
        .fiqstack       : { . = . + __FIQ_STACK_SIZE; }       align(8)
        RUN_START(__FIQ_STACK_START)
        RUN_END(__FIQ_STACK_END)
        .svcstack       : { . = . + __SVC_STACK_SIZE; }       align(8)
        RUN_START(__SVC_STACK_START)
        RUN_END(__SVC_STACK_END)
        .abortstack     : { . = . + __ABORT_STACK_SIZE; }     align(8)
        RUN_START(__ABORT_STACK_START)
        RUN_END(__ABORT_STACK_END)
        .undefinedstack : { . = . + __UNDEFINED_STACK_SIZE; } align(8)
        RUN_START(__UNDEFINED_STACK_START)
        RUN_END(__UNDEFINED_STACK_END)
    } > OCRAM

    GROUP : {
        .ARM.exidx  : {} palign(8)
        .init_array : {} palign(8)
        .fini_array : {} palign(8)
    } > OCRAM

    .bss:ENET_CPPI_DESC       (NOLOAD) : {} ALIGN (128) > CPPI_DESC
    .bss:ENET_CPDMA_OBJ_MEM   (NOLOAD) : {} ALIGN (128) > OCRAM
    .bss:ENET_DMA_PKT_MEMPOOL (NOLOAD) : {} ALIGN (128) > OCRAM

#include "shm_sections.cmd"
}

MEMORY
{
    R5F_VECS : ORIGIN = 0x00000000, LENGTH = 0x00000040
    R5F_TCMA : ORIGIN = 0x00000040, LENGTH = 0x00007FC0
    R5F_TCMB : ORIGIN = 0x00080000, LENGTH = 0x00008000
    OCRAM    : ORIGIN = 0x70100000, LENGTH = 0x000C0000
    CPPI_DESC: ORIGIN = 0x701C0000, LENGTH = 0x00004000
#include "shm_memory.cmd"
}
