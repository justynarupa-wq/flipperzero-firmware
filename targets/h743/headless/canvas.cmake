if(NOT H743_FURI_RUNTIME OR NOT H743_HEADLESS)
  message(FATAL_ERROR "Canvas requires H743_FURI_RUNTIME and H743_HEADLESS")
endif()
set(GUI "${ROOT}/applications/services/gui")
set(HS "${ROOT}/lib/heatshrink")
if(NOT EXISTS "${HS}/heatshrink_decoder.c")
  message(FATAL_ERROR "Initialize lib/heatshrink")
endif()
target_sources(h743_bringup.elf PRIVATE "${GUI}/canvas.c" "${GUI}/icon.c"
  "${GUI}/icon_animation.c" "${ROOT}/lib/toolbox/compress.c"
  "${HS}/heatshrink_decoder.c" "${HS}/heatshrink_encoder.c"
  "${ROOT}/targets/h743/headless/canvas_probe.c"
  "${ROOT}/targets/h743/headless/virtual_input.c")
target_include_directories(h743_bringup.elf PRIVATE "${ROOT}" "${ROOT}/applications/services" "${HS}")
target_compile_definitions(h743_bringup.elf PRIVATE H743_CANVAS=1)
