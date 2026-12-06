# H743 standalone bring-up
This is an isolated CMake smoke-test, not the product FBT target or Furi OS. The separate experimental FBT bring-up is documented in [`targets/f743`](../../f743/README.md). This probe reuses the repository's pinned FreeRTOS kernel and expansion protocol parser, and uses ST CMSIS startup/system files from a separate STM32CubeH7 checkout. No LCD, CC1101, NFC, BLE, RPC or flash/update commands. HSI 64 MHz first; HSE/480 MHz, caches and DMA are deferred until silicon revision and supply configuration are verified.

## Build
Install CMake, Ninja, ARM GNU Toolchain (arm-none-eabi-gcc on PATH).
From firmware root:
```sh
git submodule update --init lib/FreeRTOS-Kernel lib/mlib lib/heatshrink
git clone --recursive --branch v1.11.2 https://github.com/STMicroelectronics/STM32CubeH7.git ../STM32CubeH7
cmake -S targets/h743/bringup -B build/h743-bringup -G Ninja -DCMAKE_TOOLCHAIN_FILE=arm-gcc.cmake -DCUBE_H7=ABSOLUTE_PATH_TO_STM32CubeH7
cmake --build build/h743-bringup
```
All seven standalone CMake variants (baseline, Furi smoke, runtime, headless, Canvas, SD and USB compile-only) compile and link with the documented toolchain. This confirms host-side code generation only; no boot, GPIO, UART or peripheral behavior has been validated on hardware. Program only a non-dummy-ID image with STM32CubeProgrammer/ST-Link via SWD (flash starts at 0x08000000). Check LED PE3 and GPIO polarity. Connect ESP32-C5 UART as documented. Expected: initial heartbeat at 9600, baud negotiation, recurring heartbeat at 115200, and link-loss recovery after disconnect. Polling UART is for short heartbeat frames only; replace with interrupt-driven bounded RX/TX before RPC.

## Next integration
Use upstream Furi core rather than substitute wrappers. The separate runtime probe now links upstream Furi Core, but remains experimental and is not a product target. Audit FreeRTOS-glue and private task_control_block.h, task notifications, static allocation, timers, heap tracing and RTC dependencies before product integration. The experimental `f743` target selects `ARM_CM7/r0p1`; `f7` and `f18` continue to use `ARM_CM4F`.

## Furi smoke option
Enabled by default; links original mutex, semaphore, event flag, record and critical modules, with restricted smoke-only allocation, panic and EventLoop support. The smoke image compiles and links. Read volatile h743_furi_smoke_result in debugger: 0x46555249 is success; zero is pending or failure. Disable using -DH743_FURI_SMOKE=OFF for isolated UART test. Full Furi Thread and EventLoop remain pending; no claim of Furi OS boot or hardware test.
