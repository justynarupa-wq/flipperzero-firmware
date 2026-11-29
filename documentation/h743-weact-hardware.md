# WeAct MiniSTM32H743 + ESP32-C5
Board: STM32H743VIT6, 0.96 inch ST7735, revision not yet confirmed. HSE 25 MHz, LSE 32768 Hz, 2 MiB internal flash, 1 MiB distributed SRAM. 480 MHz is conditional on silicon revision and voltage/clock configuration; start conservatively.
Sources:
- https://github.com/WeActStudio/MiniSTM32H7xx
- https://github.com/WeActStudio/MiniSTM32H7xx/tree/master/Hardware
- https://github.com/zephyrproject-rtos/zephyr/blob/main/boards/weact/mini_stm32h743/doc/index.rst
- https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32c5/esp32-c5-devkitc-1/user_guide.html
WeAct V1.1 schematic visually checked: https://www.thebackshed.com/forum/uploads/disco4now/2024-02-08_082345_STM32H7xx%20SchDoc%20V11-WeAct100.pdf . Actual board revision not electrically verified. Check PCB revision, GPIO polarities and exposed headers before wiring.
NR=NRST, BG assumed BOOT0 (verify silkscreen), K1=PC13, user LED=PE3. Reserve NRST and BOOT0 for boot/reset. K1 proposed local pairing authorization. Keep LCD disconnected logically; reserve SPI4 PE12/PE14/PE11 and other display control pins until schematic review.
USB FS PA11/PA12; SWD PA13/PA14; SDMMC1 PC12 CLK, PD2 CMD, PC8..11 D0..3, PD4 CD. SPI1 onboard NOR PB3 SCK PB4 MISO PD7 MOSI PD6 CS. QSPI PB2 CLK PB6 NCS PD11 IO0 PD12 IO1 PE2 IO2 PD13 IO3. Reserve onboard flash buses.
## Proposed UART wiring (ESP32-C5)
STM32 USART1 PA9 TX -> C5 GPIO12 (D7) RX; PA10 RX <- GPIO11 (D6) TX; common ground, 3.3 V logic. XIAO ESP32-C5 D6/D7 are native UART0 pads; route UART1 via GPIO matrix and use USB Serial/JTAG for console. ROM boot output may still appear on TX. Start 9600 8N1 using upstream expansion protocol; negotiate 115200. Use USB Serial/JTAG for ESP logging, never print logs to bridge UART. No SPI companion transport.
K1 and LED polarity still require hardware verification.

## External radios: shared SPI2, P1 cluster
PB13 SCK, PB14 MISO, PB15 MOSI (AF5). CC1101 CSN PB12, GDO0 PD8, GDO2 PD9 (optional). nRF24 CSN PD10, CE PD14, IRQ PD15. All on P1 near SPI2, with reserved QSPI pins PD11/12/13 between them. Use silkscreen GPIO names rather than ambiguous connector numbering from secondary diagrams. Separate CS pull-ups, CE pull-down, common ground, regulated 3.3 V supply sized for module peak currents; local 100 nF + 10–47 uF decoupling. SPI mode 0, conservative initial speed. Drivers remain disabled. No SPI1/QSPI pin reuse, so onboard memory remains reserved. UART PA9/10 remains unchanged. Camera interface not enabled. K1 active high with pull-down per schematic; LED active high. Verify physical board revision.
