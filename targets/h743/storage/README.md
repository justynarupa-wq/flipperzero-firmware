# SD probe
Enable -DH743_SD=ON. STM32CubeH7 HAL and original FatFs are linked through peripherals.cmake. PLL2 uses HSI 64 MHz / 8 * 50 / 8 = 50 MHz, wide VCO; SDMMC1 one-bit polling. No writes or formatting. Expected debugger marker h743_sd_result=0x53444F4B after successful root directory listing. h743_sd_entries counts up to 1000 entries. Card detect polarity and alternate functions require actual board verification. Build and hardware tests pending. Future HSE/480 MHz clock plan must recalculate shared PLL source.
# Read-only file streaming foundation

`sd_read.h` exposes a single-reader open/read-next/close interface used by the
experimental RPC streaming transport. It uses the same `/ext` path restrictions
as stat, closes and unmounts on EOF, read error or USB disconnect, and refuses
concurrent stat/capacity operations while a reader is active. Multi-chunk reads
and disconnect cleanup are covered by host tests with a simulated backend.
Hardware tests covered a missing path and a 900-byte test file verified by
SHA-256. Card removal, disconnect during a real transfer and long-duration
operation require hardware validation.
