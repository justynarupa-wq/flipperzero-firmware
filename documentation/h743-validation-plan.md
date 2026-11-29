# H743 local bring-up validation plan

Keep each gate independently reproducible. A source file or CMake option does not constitute a passing test.

| Gate | Acceptance evidence | Status |
| --- | --- | --- |
| Host framebuffer diagnostics | Python tests pass; known pixel positions render correctly | Implemented, host tests available |
| Baseline build | Pinned dependencies, ARM toolchain version, ELF and linker map | Built locally with CubeH7 v1.11.2 and ARM GNU 12.2.1; CI validation pending |
| Clock and memory | Board revision confirmed; measured tick and stable local task execution | Pending |
| Local GUI | 1024-byte debugger dump, correct orientation, benign local drawing | Pending |
| Read-only storage | Known test file read; missing card handled without crash | Pending |
| USB diagnostics | Authorized USB identifiers; local echo and disconnect/reconnect tests | Pending |
| Reliability | Repeated local boot, heap and stack observations, documented failure results | Pending |

Record exact commit, build options, toolchain version and board revision for every hardware test. Keep unverified features marked pending. Do not enable remote command execution, RF operations or device update paths as part of these validation gates.

The standalone runtime, runtime plus USB probe, and runtime plus headless canvas configurations also compiled locally with these dependencies. The USB build used 0x0000 dummy identifiers for compilation only and must not be flashed. Compilation is not evidence of USB enumeration, RPC, or a complete FBT target.

## Runtime smoke test, 2026-11-29

The owner confirmed a WeAct STM32H743VIT6 board and reported rapid LED blinking after reset of the flashed `H743_FURI_RUNTIME=ON` image, based on commit `69c1a128` plus the LED success indicator in `main.c`. That indicator is enabled only after the runtime smoke test sets its success value, following the thread, heap, event loop and DWT checks. The 53,592-byte image had SHA-256 `a0604a84865fcdbc7032ee1a1eb614cf924a48531054331e620abf6e092aba41`, matching the DFU readback. Built on Windows using ARM GNU 12.2.1 and STM32CubeH7 v1.11.2. This is a user-reported LED observation, not a debugger readout or a reliability, USB, GUI, RPC or qFlipper test; exact board revision and measured timing remain unrecorded.

## USB/RPC experiment, 2026-11-29

The `H743_RPC=ON` build of commit `e6bd965e` was flashed and verified against DFU readback (SHA-256 `c2195f3be09ed5b5b6b571443a7e6a4915ce287b4adb585bb1f429ba71765166`). On Windows, qFlipper 1.3.3 discovered the device as H743, initialized RPC, read the protocol version and device properties, reported storage not ready and set the RTC. Screen streaming failed with not implemented, as expected. A CLI DFU request was acknowledged and interrupted the serial connection, but the device returned as a serial port rather than enumerating as DFU. Therefore automatic DFU is not yet validated. A later change to the reboot marker has been compiled but still needs hardware testing.

The subsequent `58a4ede9` image (SHA-256 `ea034a9dc5be06f9c66cd2cf3fa3cdf1fad3bb364fb9452ebb771d7ea47227ed`) was flashed and its DFU readback matched. The owner confirmed BOOT0 was released. Both the `h743_enter_dfu` CLI command and the RPC reboot-to-DFU request were acknowledged and produced the ROM DFU device `0483:df11` without button presses. After each test, dfu-util's DfuSe `:leave` download returned the board to the application. This confirms these tested transitions, not recovery from a non-booting application or correctness of qFlipper firmware updates.

## microSD investigation

The owner confirmed a card is inserted. The initial read-only SDMMC/RPC test initialized the card successfully, but FatFs returned `FR_NO_FILESYSTEM`. Reading sector zero found signature `0xaa55` and an MBR partition type `0xee` starting at LBA 1, consistent with a protective GPT MBR. The block driver rejects writes even though FatFs write-capable code is enabled to provide `f_getfree`. Do not reformat or write the card as part of diagnosis.

With the read-only GPT mapping enabled, the same card mounted and returned 32,084,328,448 total bytes and 32,084,262,912 free bytes through RPC. The image was verified by DFU readback before boot. GPT header and entry-array CRCs and partition bounds are checked; the current implementation selects the first Microsoft Basic Data partition and accepts up to 128 entries of 128 bytes. Card removal, file reads, write access and repeated-cycle reliability remain untested.

The experimental storage-stat RPC returned a directory for `/ext` and `ERROR_STORAGE_NOT_EXIST` for a deliberately missing path on the same card. Firmware was verified by DFU readback before boot. Metadata for an existing regular file remains unverified; the disk driver still rejects writes.

After that initial test, a repeated connection found the board unresponsive with the LED reported continuously lit. GCC stack-usage output showed a possible nested usage exceeding the USB task's original 4 KiB stack (`rpc_process` 1304 bytes, `f_stat` 1224 bytes, plus callers). Increasing that task to 8 KiB was followed by a verified DFU flash and two consecutive successful hardware runs checking capacity, `/ext`, a missing file, and rejection of `/ext/../outside`. This supports stack exhaustion as a cause but does not prove it without a fault trace. Regular-file metadata, card removal, and long-duration reliability remain unverified.

An experimental storage-read transport was subsequently built and flashed with DFU readback verification. On hardware, reading a deliberately absent file returned `ERROR_STORAGE_NOT_EXIST`, followed by a successful new RPC ping. Host tests with a simulated 900-byte file exercised multi-frame responses and disconnect cleanup.

With the owner's explicit authorization, a one-off test-only firmware created `/ext/H743TEST.BIN` using create-new semantics, without overwriting an existing file. Its 900-byte deterministic payload was read over RPC in multiple frames; SHA-256 matched `2f8dedd2ef53bd04a429a70cc36e20a5dff2215c984fefa65bd082d6c23bd146`. The normal firmware with its write-protected disk driver was then reflashed and verified by DFU readback, and a second RPC read produced the same hash. The test file remains on the card. This does not validate general write support or disconnect during a real transfer.

The directory-listing build was flashed and verified by DFU readback. On the connected H743, RPC listing of `/` returned `ext`, and listing `/ext` returned `H743TEST.BIN`; a subsequent RPC read of that file reproduced the same SHA-256. Host tests exercise multi-response listing and cancellation. Larger directories, real disconnects and qFlipper's file browser remain to be tested.

The file-MD5 build was flashed with DFU readback verification. RPC returned `cd78cc56979a5e3cce5c1b6e3ec4203d` for the same 900-byte test file and the expected not-found status for a missing file. Directory listing and SHA-256 verification of the subsequent read also passed. Host tests cover multi-block MD5 and cancellation; larger files and a physical disconnect during calculation remain untested.

The optional list-with-MD5 build was flashed with DFU readback verification. On the board, listing `/ext` with MD5 returned `H743TEST.BIN` and the same MD5 as the standalone request; subsequent standalone MD5 and file read also succeeded. Host tests cover two entries and cancellation during hashing. Multiple real directory entries, hash failures and physical disconnect during hashing still need hardware testing.
