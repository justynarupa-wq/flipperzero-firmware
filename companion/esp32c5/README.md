# ESP32-C5 UART expansion probe
Use ESP-IDF with ESP32-C5 support (e.g. 5.5 or later; exact version not validated).
From this directory:
```sh
idf.py set-target esp32c5
idf.py build
idf.py -p PORT flash monitor
```
UART1 GPIO11 (D6) TX, GPIO12 (D7) RX; cross to H743 PA10 RX and PA9 TX respectively. Common ground and 3.3 V logic. Verify actual board headers. Host must start the original expansion worker at 9600 and send its initial heartbeat; this probe negotiates 115200 then exchanges heartbeat frames. On a lost connection restart the host worker if necessary. No RPC, BLE, remote access, OTG or update commands enabled. The H743 HAL and worker startup are not implemented yet; use a compatible test host for bring-up. Build and hardware tests pending.
