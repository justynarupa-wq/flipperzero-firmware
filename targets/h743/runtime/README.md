# H743 experimental Furi runtime
The runtime is a separate build configuration, not the complete Flipper firmware. The original Furi Thread, EventLoop, synchronization, record, log, string, stream buffer and timer sources are selected directly. The upstream heap source is compiled directly with H743 linker bounds; a separate 128 KiB monotonic AXI-SRAM pool backs permanent service allocations. The H743 allocator implements zeroed `calloc`, bounded `realloc`, and aligned allocations, and reuses upstream heap tracing. Do not mix the stock `heap_4` with this configuration.

## Build
Follow ../bringup/README.md to obtain STM32CubeH7 and initialize lib/FreeRTOS-Kernel plus lib/mlib. Use a fresh build directory:
```sh
cmake -S targets/h743/bringup -B build/h743-runtime -G Ninja -DCMAKE_TOOLCHAIN_FILE=arm-gcc.cmake -DCUBE_H7=ABSOLUTE_PATH_TO_STM32CubeH7 -DH743_FURI_RUNTIME=ON
cmake --build build/h743-runtime
```
The default smoke build is unchanged in intent; this configuration supersedes the smoke option when enabled. The runtime configuration currently compiles and links; its on-device self-test has not been run.

## Acceptance checks
- Boot at conservative HSI 64 MHz; check DWT cycle count and microsecond timeout.
- Inspect volatile h743_runtime_result: 0x46555249 is success only after original FuriThread starts/joins, the event loop stops, `calloc` zeroes memory, `realloc` preserves content, aligned allocation meets 32-byte alignment, the AXI service pool allocates, SysTick accounting advances and per-thread heap tracing reports zero remaining allocations.
- RTC starts LSE with a bounded wait, does not reset a preexisting backup clock source, provides backup registers and UTC calendar set/get plus timestamp. If no usable LSE clock is available, the calendar is unavailable; set/get fail explicitly. A newly initialized calendar requires a valid date from the host; no fabricated default time.
- RTC alarm IRQ, remaining RTC API, heap canary randomness, external IRQ dispatch and complete fault reporting are still pending. Cortex faults record stacked registers and SCB status in `.noinit`; DWT comparators and SysTick timing compile but are not hardware-tested. GPIO HAL is only a placeholder header. This generic `f743_runtime` build has no USB CDC, BLE, RPC or application loader; `f743_lcd` separately adds qFlipper CDC/RPC and SD-backed Storage.
- Confirm actual PCB revision and RTC register behavior on hardware. Check heap bounds, thread deletion and TCB layout against the pinned kernel before enabling production use.
