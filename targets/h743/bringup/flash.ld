ENTRY(Reset_Handler)
MEMORY {
 FLASH (rx) : ORIGIN = 0x08000000, LENGTH = 2048K
 RAM (rw) : ORIGIN = 0x24000000, LENGTH = 512K
 DFU_REQUEST (rw) : ORIGIN = 0x20000000, LENGTH = 32
}
_estack = ORIGIN(RAM) + LENGTH(RAM);
SECTIONS {
 .isr_vector : { . = ALIGN(4); KEEP(*(.isr_vector)) } > FLASH
 .text : { *(.text*) *(.rodata*) KEEP(*(.init)) KEEP(*(.fini)) . = ALIGN(4); } > FLASH
 .ARM.extab : { *(.ARM.extab*) } > FLASH
 .ARM.exidx : { __exidx_start = .; *(.ARM.exidx*) __exidx_end = .; } > FLASH
 .preinit_array (READONLY) : { PROVIDE_HIDDEN(__preinit_array_start = .); KEEP(*(.preinit_array*)) PROVIDE_HIDDEN(__preinit_array_end = .); } > FLASH
 .init_array (READONLY) : { PROVIDE_HIDDEN(__init_array_start = .); KEEP(*(SORT(.init_array.*))) KEEP(*(.init_array*)) PROVIDE_HIDDEN(__init_array_end = .); } > FLASH
 .fini_array (READONLY) : { PROVIDE_HIDDEN(__fini_array_start = .); KEEP(*(SORT(.fini_array.*))) KEEP(*(.fini_array*)) PROVIDE_HIDDEN(__fini_array_end = .); } > FLASH
 .data : { . = ALIGN(4); _sdata = .; *(.data*) . = ALIGN(4); _edata = .; } > RAM AT> FLASH
 _sidata = LOADADDR(.data);
 .bss (NOLOAD) : { . = ALIGN(8); _sbss = .; *(.bss*) *(COMMON) . = ALIGN(8); _ebss = .; } > RAM
 .noinit (NOLOAD) : { . = ALIGN(8); KEEP(*(.noinit*)) . = ALIGN(8); } > RAM
 .dfu_request (NOLOAD) : { . = ALIGN(4); KEEP(*(.dfu_request)) . = ALIGN(4); } > DFU_REQUEST
 . = ALIGN(8); end = .; _end = .;
 .furi_heap (NOLOAD) : { . = ALIGN(8); __heap_start__ = .; . += 192K; __heap_end__ = .; } > RAM
 .furi_pool (NOLOAD) : { . = ALIGN(32); __pool_start__ = .; . += 128K; . = ALIGN(32); __pool_end__ = .; } > RAM
 ASSERT(__pool_end__ <= _estack - 4096, "RAM overflow: reserve main stack")
}
