# SD probe
Read-only, single-owner FatFs disk backend. SDMMC clock and STM32 HAL integration remain pending; do not enable this source in a production build yet. Card detect polarity and GPIO alternate function must be verified on actual PCB. No format or write commands. Expected debugger marker h743_sd_result=0x53444F4B after successful directory listing.
