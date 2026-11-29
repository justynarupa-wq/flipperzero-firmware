cmake_minimum_required(VERSION 3.20)
project(h743_bringup C ASM)
set(CMAKE_C_STANDARD 11)
set(CUBE_H7 "" CACHE PATH "STM32CubeH7 checkout (recursive)")
set(CMSIS "${CUBE_H7}/Drivers/CMSIS")
set(DEVICE "${CMSIS}/Device/ST/STM32H7xx")
set(KERNEL "${CMAKE_CURRENT_LIST_DIR}/../../../lib/FreeRTOS-Kernel")
set(PORT "${KERNEL}/portable/GCC/ARM_CM7/r0p1")
if(NOT EXISTS "${PORT}/port.c" OR NOT EXISTS "${DEVICE}/Source/Templates/gcc/startup_stm32h743xx.s")
  message(FATAL_ERROR "Initialize FreeRTOS submodule and provide -DCUBE_H7=... (recursive checkout)")
endif()
add_executable(h743_bringup.elf main.c h743_serial.c
  "${DEVICE}/Source/Templates/gcc/startup_stm32h743xx.s"
  "${DEVICE}/Source/Templates/system_stm32h7xx.c"
  "${KERNEL}/tasks.c" "${KERNEL}/queue.c" "${KERNEL}/list.c" "${KERNEL}/stream_buffer.c" "${KERNEL}/timers.c" "${KERNEL}/event_groups.c"
  "${KERNEL}/portable/MemMang/heap_4.c" "${PORT}/port.c")
target_include_directories(h743_bringup.elf PRIVATE . "${CMSIS}/Include" "${DEVICE}/Include" "${KERNEL}/include" "${PORT}" "../../../applications/services/expansion")
target_compile_definitions(h743_bringup.elf PRIVATE STM32H743xx CORE_CM7)
target_compile_options(h743_bringup.elf PRIVATE -mcpu=cortex-m7 -mthumb -mfpu=fpv5-d16 -mfloat-abi=hard -ffunction-sections -fdata-sections -Wall -Wextra -Og -g3)
target_link_options(h743_bringup.elf PRIVATE -mcpu=cortex-m7 -mthumb -mfpu=fpv5-d16 -mfloat-abi=hard --specs=nano.specs --specs=nosys.specs "-T${CMAKE_CURRENT_SOURCE_DIR}/flash.ld" -Wl,--gc-sections,-Map=h743_bringup.map)
add_custom_command(TARGET h743_bringup.elf POST_BUILD COMMAND arm-none-eabi-objcopy -O binary $<TARGET_FILE:h743_bringup.elf> h743_bringup.bin)
