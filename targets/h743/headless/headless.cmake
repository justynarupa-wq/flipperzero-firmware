set(U8G2_DIR "${ROOT}/lib/u8g2")
file(GLOB U8G2_SOURCES CONFIGURE_DEPENDS "${U8G2_DIR}/*.c")
list(FILTER U8G2_SOURCES EXCLUDE REGEX "/u8g2_glue\\.c$")
target_sources(h743_bringup.elf PRIVATE ${U8G2_SOURCES}
  "${ROOT}/targets/h743/headless/u8g2_headless.c"
  "${ROOT}/targets/h743/headless/headless_test.c")
target_include_directories(h743_bringup.elf PRIVATE "${U8G2_DIR}")
target_compile_definitions(h743_bringup.elf PRIVATE H743_HEADLESS=1)
