# H743 experimental Furi runtime
The full runtime is a separate build configuration, not the complete Flipper firmware. The original Furi Thread, EventLoop, synchronization, record, log, string, stream buffer and timer sources are selected directly. The upstream heap source is adapted at CMake configure time to H743 headers and linker bounds; the H743 allocator wrappers retain zero-filled allocation and bounded realloc copying. Upstream heap tracing is reused. Heap size is 192 KiB in AXI SRAM. Do not mix the stock heap_4 or the earlier smoke-only allocator with this configuration.

## Build
Follow ../bringup/README.md to obtain STM32CubeH7 and initialize lib/FreeRTOS-Kernel plus lib/mlib. Use a fresh build directory:
```sh
cmake -S targets/h743/bringup -B build/h743-runtime -G Ninja -DCMAKE_TOOLCHAIN_FILE=arm-gcc.cmake -DCUBE_H7=ABSOLUTE_PATH_TO_STM32CubeH7 -DH743_FURI_RUNTIME=ON
cmake --build build/h743-runtime
```
The default smoke build is unchanged in intent; this configuration supersedes the smoke option when enabled. No successful compile has been recorded yet.

## Acceptance checks
- Boot at conservative HSI 64 MHz; check DWT cycle count and microsecond timeout.
- Inspect volatile h743_runtime_result: 0x46555249 is success only after original FuriThread starts/joins, an EventLoop deferred callback stops the loop, realloc preserves content and per-thread heap tracing reports zero remaining allocations.
- RTC starts LSE with a bounded wait, does not reset a preexisting backup clock source, provides backup registers and UTC calendar set/get plus timestamp. If no usable LSE clock is available, the calendar is unavailable; set/get fail explicitly. A newly initialized calendar requires a valid date from the host; no fabricated default time.
- RTC alarm IRQ, remaining RTC API, DWT hardware watchpoints, heap canary randomness, full fault reporting, ISR runtime accounting, separate service pool and FBT integration are still pending. GPIO HAL is only a placeholder header. No USB CDC, BLE, RPC or application loader in this build.
- Confirm actual PCB revision and RTC register behavior on hardware. Check heap bounds, thread deletion and TCB layout against the pinned kernel before enabling production use.
