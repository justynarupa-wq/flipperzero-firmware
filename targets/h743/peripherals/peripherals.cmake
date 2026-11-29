set(HAL "${CUBE_H7}/Drivers/STM32H7xx_HAL_Driver")
set(PER "${ROOT}/targets/h743/peripherals")
target_include_directories(h743_bringup.elf PRIVATE "${PER}" "${HAL}/Inc")
target_sources(h743_bringup.elf PRIVATE "${PER}/hal_time.c"
  "${HAL}/Src/stm32h7xx_hal.c" "${HAL}/Src/stm32h7xx_hal_rcc.c"
  "${HAL}/Src/stm32h7xx_hal_rcc_ex.c" "${HAL}/Src/stm32h7xx_hal_gpio.c"
  "${HAL}/Src/stm32h7xx_hal_cortex.c" "${HAL}/Src/stm32h7xx_hal_pwr.c"
  "${HAL}/Src/stm32h7xx_hal_pwr_ex.c" "${HAL}/Src/stm32h7xx_hal_dma.c")
if(H743_SD)
  target_sources(h743_bringup.elf PRIVATE "${ROOT}/targets/h743/storage/sd_probe.c" "${ROOT}/targets/h743/storage/gpt.c" "${ROOT}/targets/h743/storage/storage_path.c"
    "${HAL}/Src/stm32h7xx_hal_sd.c" "${HAL}/Src/stm32h7xx_ll_sdmmc.c"
    "${ROOT}/lib/fatfs/ff.c" "${ROOT}/lib/fatfs/option/unicode.c")
  target_include_directories(h743_bringup.elf PRIVATE "${ROOT}/targets/h743/storage" "${ROOT}/lib/fatfs")
  target_compile_definitions(h743_bringup.elf PRIVATE H743_SD=1)
endif()
if(H743_USB)
  set(USB "${CUBE_H7}/Middlewares/ST/STM32_USB_Device_Library")
  target_sources(h743_bringup.elf PRIVATE "${ROOT}/targets/h743/usb/cdc_probe.c"
    "${ROOT}/targets/h743/usb/rpc_start.c"
    "${HAL}/Src/stm32h7xx_hal_pcd.c" "${HAL}/Src/stm32h7xx_hal_pcd_ex.c"
    "${HAL}/Src/stm32h7xx_ll_usb.c"
    "${USB}/Core/Src/usbd_core.c" "${USB}/Core/Src/usbd_ctlreq.c"
    "${USB}/Core/Src/usbd_ioreq.c" "${USB}/Class/CDC/Src/usbd_cdc.c")
  target_include_directories(h743_bringup.elf PRIVATE "${ROOT}/targets/h743/usb"
    "${USB}/Core/Inc" "${USB}/Class/CDC/Inc")
  target_compile_definitions(h743_bringup.elf PRIVATE H743_USB=1)
endif()
