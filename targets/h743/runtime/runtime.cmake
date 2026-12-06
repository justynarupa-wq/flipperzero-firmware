# Full core experiment, isolated from the known smoke configuration.
set(RUNTIME "${ROOT}/targets/h743/runtime")
file(GLOB CORE CONFIGURE_DEPENDS "${ROOT}/furi/core/*.c")
list(FILTER CORE EXCLUDE REGEX "/(check|memmgr|memmgr_heap)\\.c$")
target_sources(h743_bringup.elf PRIVATE ${CORE} "${ROOT}/furi/furi.c" "${ROOT}/lib/datetime/datetime.c"
  "${ROOT}/furi/core/memmgr_heap.c"
  "${RUNTIME}/runtime_support.c" "${RUNTIME}/runtime_test.c"
  "${RUNTIME}/furi_hal_rtc.c" "${RUNTIME}/furi_hal_cortex.c"
  "${RUNTIME}/furi_hal_fault.c")
target_include_directories(h743_bringup.elf PRIVATE "${RUNTIME}" "${ROOT}/furi"
  "${ROOT}/lib" "${ROOT}/lib/mlib" "${ROOT}/lib/FreeRTOS-glue"
  "${ROOT}/targets/furi_hal_include" "${ROOT}/targets/f7/furi_hal")
target_compile_definitions(h743_bringup.elf PRIVATE H743_FURI_RUNTIME=1 FURI_TARGET_H743=1)
target_compile_options(h743_bringup.elf PRIVATE "SHELL:-include stdlib.h" "SHELL:-include assert.h"
  -fno-builtin-malloc -fno-builtin-calloc -fno-builtin-realloc -fno-builtin-free)
