# STM32H743 headless port

Baseline: upstream dev be4fb60ebd1a37e6c7217093f7038694196e1723. Existing targets f7 and f18 use STM32WB; f18 inherits f7 and is not an H743 port.

## Scope and status
Owner clarified that checked boxes were requested implementation, not completed work. The standalone H743 CMake variants cross-compile and link; the connected board has verified the CDC echo and software entry into the factory ROM DFU, but full GUI/runtime integration and input, SD, UART behavior remain unverified. Hardware: WeAct STM32H743VIT6 0.96 inch + ESP32-C5. See [hardware mapping](h743-weact-hardware.md). The initial headless scope excluded physical LCD, CC1101 and NFC; a separate experimental [`f743_lcd` image](../targets/h743/display/README.md) now supports SPI LCD profiles, and the user confirmed visible backlight and image on the documented WeAct/J8 assembly. CC1101 and NFC remain outside this initial build. Retain virtual 128x64 GUI and RPC input. NR and BOOT0 reserved; K1 local confirmation.

## Implementation gates (hardware and product gates remain pending)
- [x] Record proposed board pin mapping and companion wiring.
- [ ] Verify actual PCB revision, GPIO assignments and polarity before hardware acceptance.
- [x] Add experimental `f743` target configuration, Cortex-M7 flags, FreeRTOS CM7 port and buildable FBT bring-up image (compile/link only).
- [ ] Boot at conservative HSI 64 MHz; validate the board revision and clock configuration before increasing frequency.
- [x] USB CDC echo and service entry to factory ROM DFU verified on the connected board (`0x1209:0x0001`, private testing only).
- [ ] UART console and cache/DMA validation; USB electrical, HSI48 accuracy and board-revision checks remain pending.
- [x] Add the FBT Furi Core runtime and embedded tests for threads, synchronization, records, events, timers, heap and pool (compile/link only).
- [ ] Execute the runtime marker on hardware and validate loader/services; these product services remain unintegrated.
- [x] Add FBT compile/link probe for virtual framebuffer, upstream Canvas and virtual input.
- [ ] Integrate input with the product service; validate protobuf RPC, qFlipper USB and microSD on hardware.
- [ ] UART-only bridge using upstream expansion protocol, initial 9600 baud and negotiated 115200, bounded framing, backpressure and disconnect handling. No SPI transport. Reject OTG and unsafe update commands on H743.
- [ ] ESP32-C5 ESP-IDF/NimBLE firmware and compatible GATT services (later milestone).
- [ ] Authenticated encrypted pairing, local K1 confirmation and USB console passkey; bond reset, no default PIN or unauthenticated RPC fallback.
- [ ] Android/iOS acceptance tests.

Do not merge until builds and hardware acceptance tests pass. Disable stock update/DFU commands until dedicated H743 implementation is validated. The experimental `f743` target is bring-up only, not a complete product firmware target.

## Bring-up implementation
Added [standalone CMake smoke test](../targets/h743/bringup/README.md) with vendor CMSIS startup, AXI SRAM linker map, Cortex-M7 FreeRTOS port, two tasks and UART expansion heartbeat/baud negotiation. The baseline, smoke and additional CMake probe variants compile and link; the ESP32-C5 heartbeat and all board-level acceptance remain pending. Separate [`f743_bringup`, `f743_runtime`, `f743_canvas`, `f743_lcd`, `f743_sd` and `f743_usb` FBT aliases](../targets/f743/README.md) compile and link; standard application firmware, production Furi HAL, interrupt-driven serial, RPC and verified product packaging remain unimplemented. Initial clock is HSI 64 MHz, not 480 MHz. No application or security functionality is claimed. The bring-up baseline remains headless; LCD output is provided separately by `f743_lcd`.

## Experimental Furi runtime
See [runtime README](../targets/h743/runtime/README.md). CMake option H743_FURI_RUNTIME=ON selects upstream Furi Core including Thread/EventLoop, the original heap, a bounded AXI-SRAM service pool, STM32H743 DWT and partial RTC HAL. The runtime compiles and links; its volatile self-test marker and all hardware validation remain unverified. ISR timing currently accounts FreeRTOS SysTick only, not external interrupts. No complete Flipper application, USB or Companion App compatibility is claimed.

## Peripheral probes
Optional H743_SD and H743_USB builds select STM32CubeH7 HAL, read-only FatFs/SDMMC1 and a USB CDC maintenance implementation; both compile and link. CDC echo and ROM-DFU entry were tested on hardware, but SD behavior has not. USB requires an assigned VID/PID for distribution; the CI dummy-ID image is compile-only and must not be flashed. No RPC or qFlipper compatibility yet. See targets/h743/storage and targets/h743/usb README files.

## Automated compile gate
`.github/workflows/h743-build.yml` builds the baseline, Furi smoke, experimental runtime, headless framebuffer, Canvas, SD and USB compile-only configurations, plus the `f743_bringup`, `f743_runtime`, `f743_canvas`, `f743_sd` and `f743_usb` FBT aliases, on pull requests (and on the `h743-headless` branch or manual dispatch); `f743_lcd` is not currently built by CI. Host tests exercise the ROM-DFU command parser, virtual-input event ordering and SD sector bounds. Jobs verify their ELF/map outputs and publish short-lived artifacts. The USB jobs use dummy IDs solely to compile; they must never be flashed. These are cross-compile/link and host-unit checks, not hardware acceptance: clock, RTC, cache/DMA, GPIO, SD, UART and companion behavior still require the documented board-level checks.
