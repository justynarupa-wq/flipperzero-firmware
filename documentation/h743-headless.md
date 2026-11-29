# STM32H743 headless port

Baseline: upstream dev be4fb60ebd1a37e6c7217093f7038694196e1723. Existing targets f7 and f18 use STM32WB; f18 inherits f7 and is not an H743 port.

## Status
The owner reports startup, 480 MHz clock, FreeRTOS, UART, USB CDC, Furi core, loader, virtual GUI/input, protobuf RPC, qFlipper, microSD and UART–BLE bridge as complete. These implementations have not been located in this baseline and are not independently verified. Import their source and build instructions before replacing any existing functionality.

## Integration gates
- [ ] Import H743 target and board configuration, clock source and silicon revision, linker map and FreeRTOS port.
- [ ] Reproduce firmware build and boot; verify DMA/cache coherency, USB CDC and storage.
- [ ] Reproduce RPC screen streaming and virtual input on USB with qFlipper. Disable incompatible update/DFU paths.
- [ ] Import UART bridge, document framing, flow control, baud rate and pinout.
- [ ] Implement ESP32-S3 BLE transport against the pinned upstream serial GATT service and device information profile, with bounded buffers and connection teardown.
- [ ] Require authenticated encrypted pairing with a locally accessible USB console for passkey confirmation and explicit bond reset; no default PIN or unauthenticated RPC fallback.
- [ ] Verify Android and iOS discovery, pairing, RPC ping, virtual screen and input, disconnect/reconnect, malformed frames and rejection of unauthenticated clients.

Use a separate branch; do not merge until builds and hardware acceptance tests pass. No physical LCD is required; retain the 128x64 virtual framebuffer. Device-specific flash/update commands must remain disabled until a dedicated H743 implementation is validated.
