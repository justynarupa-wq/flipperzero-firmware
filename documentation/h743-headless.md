# STM32H743 headless port

Baseline: upstream dev be4fb60ebd1a37e6c7217093f7038694196e1723. Existing targets f7 and f18 use STM32WB; f18 inherits f7 and is not an H743 port.

## Scope and status
Owner clarified that checked boxes were requested implementation, not completed work. No H743 runtime has been verified. Hardware: WeAct STM32H743VIT6 0.96 inch + ESP32-C5. See [hardware mapping](h743-weact-hardware.md). Physical LCD, CC1101 and NFC are excluded from initial build. Retain virtual 128x64 GUI and RPC input. NR and BOOT0 reserved; K1 local confirmation.

## Implementation gates (all pending except board documentation)
- [x] Record board pin mapping and proposed companion wiring; verify actual PCB revision before hardware testing.
- [ ] Create standalone H743 target, startup, linker map, clock tree and FreeRTOS Cortex-M7 port; build and boot at supported clock up to 480 MHz.
- [ ] UART console, USB CDC and cache/DMA validation.
- [ ] Furi threads, mutexes, semaphores, records, events, memory, loader and service tests.
- [ ] Virtual framebuffer and input, protobuf RPC, qFlipper USB test and microSD.
- [ ] UART-only bridge using upstream expansion protocol, initial 9600 baud and negotiated 115200, bounded framing, backpressure and disconnect handling. No SPI transport. Reject OTG and unsafe update commands on H743.
- [ ] ESP32-C5 ESP-IDF/NimBLE firmware and compatible GATT services (later milestone).
- [ ] Authenticated encrypted pairing, local K1 confirmation and USB console passkey; bond reset, no default PIN or unauthenticated RPC fallback.
- [ ] Android/iOS acceptance tests.

Do not merge until builds and hardware acceptance tests pass. Disable stock update/DFU commands until dedicated H743 implementation is validated. Board header constants are not a complete FBT target.

## Bring-up implementation
Added [standalone CMake smoke test](../targets/h743/bringup/README.md) with vendor CMSIS startup, AXI SRAM linker map, Cortex-M7 FreeRTOS port, two tasks and UART expansion heartbeat/baud negotiation. ESP32-C5 has a corresponding heartbeat probe. Both builds and hardware acceptance remain pending. Initial clock is HSI 64 MHz, not 480 MHz. The full FBT target, interrupt-driven serial HAL, USB CDC, Furi core and RPC remain unimplemented; no application or security functionality is claimed. No physical LCD, CC1101 or NFC in initial build.

## Experimental Furi runtime
See [runtime README](../targets/h743/runtime/README.md). CMake option H743_FURI_RUNTIME=ON selects upstream Furi Core including Thread/EventLoop, adapted original heap, STM32H743 DWT and partial RTC HAL. Source integration and self-test are added; compile and hardware validation remain open. No complete Flipper application, USB or Companion App compatibility is claimed.

## Peripheral probes
Optional H743_SD and H743_USB builds now select STM32CubeH7 HAL, read-only FatFs/SDMMC1 and a USB CDC echo implementation. Neither build has been compiled or hardware-tested. USB requires authorized VID/PID; no RPC or qFlipper compatibility yet. See targets/h743/storage and targets/h743/usb README files.
