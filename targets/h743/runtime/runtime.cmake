# Full core experiment, isolated from the known smoke configuration.
set(RUNTIME "${ROOT}/targets/h743/runtime")
file(READ "${ROOT}/furi/core/memmgr_heap.c" HEAP_SRC)
string(REPLACE "#include \"memmgr_heap.h\"" "#include \"core/memmgr_heap.h\"" HEAP_SRC "${HEAP_SRC}")
string(REPLACE "#include \"check.h\"" "#include \"core/check.h\"" HEAP_SRC "${HEAP_SRC}")
string(REPLACE "#include <stm32wbxx.h>" "#include <stm32h7xx.h>" HEAP_SRC "${HEAP_SRC}")
string(REPLACE "#include <stm32wb55_linker.h>" "extern uint8_t __heap_start__, __heap_end__;" HEAP_SRC "${HEAP_SRC}")
string(REPLACE "SRAM_BASE + 1024 * 256" "(size_t)&__heap_end__" HEAP_SRC "${HEAP_SRC}")
string(REPLACE ">= SRAM_BASE" ">= (size_t)&__heap_start__" HEAP_SRC "${HEAP_SRC}")
string(APPEND HEAP_SRC "\nsize_t h743_heap_payload_size(const void* ptr) { const BlockLink_t* b=(const BlockLink_t*)((const uint8_t*)ptr-xHeapStructSize); configASSERT(heapBLOCK_IS_ALLOCATED(b)); return (b->xBlockSize & ~heapBLOCK_ALLOCATED_BITMASK)-xHeapStructSize; }\n")
file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/h743_heap.c" "${HEAP_SRC}")
file(GLOB CORE CONFIGURE_DEPENDS "${ROOT}/furi/core/*.c")
list(FILTER CORE EXCLUDE REGEX "/(check|memmgr|memmgr_heap)\\.c$")
target_sources(h743_bringup.elf PRIVATE ${CORE} "${ROOT}/furi/furi.c" "${ROOT}/lib/datetime/datetime.c"
  "${CMAKE_CURRENT_BINARY_DIR}/h743_heap.c"
  "${RUNTIME}/runtime_support.c" "${RUNTIME}/runtime_test.c"
  "${RUNTIME}/furi_hal_rtc.c" "${RUNTIME}/furi_hal_cortex.c")
target_include_directories(h743_bringup.elf PRIVATE "${RUNTIME}" "${ROOT}/furi"
  "${ROOT}/lib" "${ROOT}/lib/mlib" "${ROOT}/lib/FreeRTOS-glue"
  "${ROOT}/targets/furi_hal_include" "${ROOT}/targets/f7/furi_hal")
target_compile_definitions(h743_bringup.elf PRIVATE H743_FURI_RUNTIME=1)
target_compile_options(h743_bringup.elf PRIVATE "SHELL:-include stdlib.h" "SHELL:-include assert.h" -fno-builtin-malloc -fno-builtin-calloc -fno-builtin-realloc -fno-builtin-free)
