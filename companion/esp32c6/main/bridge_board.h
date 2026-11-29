#pragma once
/* Proposed ESP32-C6 DevKitC-1 UART1 mapping; verify actual board headers. */
#define BRIDGE_UART_PORT 1
#define BRIDGE_UART_TX_GPIO 20
#define BRIDGE_UART_RX_GPIO 21
#define BRIDGE_UART_BAUD 115200
/* Do not enable BLE RPC until authenticated pairing and bounded flow control are implemented. */
