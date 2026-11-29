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
## Proposed coprocessor wiring
STM32 SPI2 master AF5 PB13 SCK -> C5 GPIO6; PB15 MOSI -> GPIO0; PB14 MISO <- GPIO1; PB12 GPIO CS -> GPIO23; PB11 GPIO READY <- GPIO24. Common GND, 3.3 V only. ESP32-C5 SPI2 slave via GPIO matrix, mode 0, initial 1 MHz. READY active high means transaction queued; master must wait for READY low then high after each transaction. External pull-down on READY and pull-up on CS recommended. No physical test; verify headers and PCB revision. GPIO0/1 must not be used by external 32 kHz crystal. Avoid C5 straps 2/3/7/25/26/27/28, flash GPIO16–22, USB 13/14, UART0 11/12.
Optional UART fallback: STM32 PA9 TX -> C5 GPIO5 RX; PA10 RX <- GPIO4 TX; conflicts with external JTAG on C5, not used concurrently unless explicitly configured. 115200 8N1.
K1 PC13 active high with pull-down; PE3 LED active high; LCD DC PE13 reserved. Sources: https://docs.espressif.com/projects/esp-idf/en/stable/esp32c5/api-reference/peripherals/spi_slave.html and https://github.com/zephyrproject-rtos/zephyr/blob/main/boards/weact/mini_stm32h743/mini_stm32h743.dts .
