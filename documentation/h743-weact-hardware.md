# WeAct MiniSTM32H743 + ESP32-C5
Board: STM32H743VIT6, 0.96 inch ST7735, revision not yet confirmed. HSE 25 MHz, LSE 32768 Hz, 2 MiB internal flash, 1 MiB distributed SRAM. 480 MHz is conditional on silicon revision and voltage/clock configuration; start conservatively.
Sources:
- https://github.com/WeActStudio/MiniSTM32H7xx
- https://github.com/WeActStudio/MiniSTM32H7xx/tree/master/Hardware
- https://github.com/zephyrproject-rtos/zephyr/blob/main/boards/weact/mini_stm32h743/doc/index.rst
- https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32c5/esp32-c5-devkitc-1/user_guide.html
Vendor schematic PDF was not readable in this session; mapping corroborated by vendor README and Zephyr board documentation, not electrically tested. Check PCB revision, GPIO polarities and exposed headers before wiring.
NR=NRST, BG assumed BOOT0 (verify silkscreen), K1=PC13, user LED=PE3. Reserve NRST and BOOT0 for boot/reset. K1 proposed local pairing authorization. Keep LCD disconnected logically; reserve SPI4 PE12/PE14/PE11 and other display control pins until schematic review.
USB FS PA11/PA12; SWD PA13/PA14; SDMMC1 PC12 CLK, PD2 CMD, PC8..11 D0..3, PD4 CD. SPI1 onboard NOR PB3 SCK PB4 MISO PD7 MOSI PD6 CS. QSPI PB2 CLK PB6 NCS PD11 IO0 PD12 IO1 PE2 IO2 PD13 IO3. Reserve onboard flash buses.
## Proposed UART wiring (ESP32-C5)
STM32 USART1 PA9 TX -> C5 GPIO5 RX; PA10 RX <- GPIO4 TX; common ground, 3.3 V logic. GPIO4/5 may conflict with external JTAG; verify exact C5 board. Start 9600 8N1 using upstream expansion protocol; negotiate 115200. Keep UART0 for ESP logging, never print logs to bridge UART. No SPI companion transport.
K1 and LED polarity still require hardware verification.

## External radio modules (owner-selected mapping)
SPI1 AF5: PA5 SCK, PB5 MOSI, PB4 MISO. CC1101 CSN PD0, GDO0 PA1 (EXTI1 candidate); nRF24L01+ CSN PA4, CE PB2. Both 3.3 V logic/supply, common ground. NRF IRQ and CC1101 GDO2 not assigned. Initial SPI mode 0, target ~2 MHz. Use exclusive bus ownership; both CSN high at idle, CE low. No radio drivers enabled yet.
PB4 is shared with onboard SPI NOR MISO; hold its PD6 CS high before configuring SPI. PB2 is onboard QSPI CLK; disable QSPI and hold PB6 NCS high before driving CE. Both NOR drivers disabled for this pin profile. Do not initialize DCMI or full JTAG (PB4 NJTRST); SWD remains available. Verify actual PCB revision and CS pull-ups during reset. Sources: ST STM32H743 datasheet and https://github.com/zephyrproject-rtos/zephyr/blob/main/boards/weact/mini_stm32h743/doc/index.rst .
