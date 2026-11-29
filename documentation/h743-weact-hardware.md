# WeAct MiniSTM32H743 + ESP32-C6
Board: STM32H743VIT6, 0.96 inch ST7735, revision not yet confirmed. HSE 25 MHz, LSE 32768 Hz, 2 MiB internal flash, 1 MiB distributed SRAM. 480 MHz is conditional on silicon revision and voltage/clock configuration; start conservatively.
Sources:
- https://github.com/WeActStudio/MiniSTM32H7xx
- https://github.com/WeActStudio/MiniSTM32H7xx/tree/master/Hardware
- https://github.com/zephyrproject-rtos/zephyr/blob/main/boards/weact/mini_stm32h743/doc/index.rst
- https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32c6/esp32-c6-devkitc-1/user_guide.html
Vendor schematic PDF was not readable in this session; mapping corroborated by vendor README and Zephyr board documentation, not electrically tested. Check PCB revision, GPIO polarities and exposed headers before wiring.
NR=NRST, BG assumed BOOT0 (verify silkscreen), K1=PC13, user LED=PE3. Reserve NRST and BOOT0 for boot/reset. K1 proposed local pairing authorization. Keep LCD disconnected logically; reserve SPI4 PE12/PE14/PE11 and other display control pins until schematic review.
USB FS PA11/PA12; SWD PA13/PA14; SDMMC1 PC12 CLK, PD2 CMD, PC8..11 D0..3, PD4 CD. SPI1 onboard NOR PB3 SCK PB4 MISO PD7 MOSI PD6 CS. QSPI PB2 CLK PB6 NCS PD11 IO0 PD12 IO1 PE2 IO2 PD13 IO3. Reserve onboard flash buses.
## Proposed coprocessor wiring (not factory mapping)
STM32 USART1 PA9 TX -> ESP32-C6 GPIO5 RX (UART1 via GPIO matrix).
STM32 USART1 PA10 RX <- ESP32-C6 GPIO4 TX (UART1 via GPIO matrix).
Common GND; 3.3 V logic only; power each board via its supported supply, avoid tying regulator outputs. ESP32-C6 DevKitC-1 exposes GPIO4/5; exact C6 board unspecified. GPIO4/5 may be strapping pins on C6; prefer GPIO20 TX and GPIO21 RX instead on DevKitC-1, avoiding strapping and UART0. Final proposed wiring: PA9 -> GPIO21, PA10 <- GPIO20. Verify exposed pins on actual C6 board. Leave UART0 GPIO16/17 for console and GPIO12/13 for USB. Disconnect bridge during STM32 ROM UART recovery if needed. Start 115200 8N1; implement bounded transport and backpressure before increasing baud.
