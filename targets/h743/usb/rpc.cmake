find_package(Python3 REQUIRED COMPONENTS Interpreter)
set(PROTO_DIR "${ROOT}/assets/protobuf")
set(PROTO_OUT "${CMAKE_CURRENT_BINARY_DIR}/protobuf")
set(NANOPB "${ROOT}/lib/nanopb")
file(GLOB PROTO_FILES CONFIGURE_DEPENDS "${PROTO_DIR}/*.proto")
file(GLOB PROTO_OPTIONS CONFIGURE_DEPENDS "${PROTO_DIR}/*.options")
if(NOT PROTO_FILES OR NOT EXISTS "${NANOPB}/pb_encode.c")
  message(FATAL_ERROR "Initialize assets/protobuf and lib/nanopb submodules")
endif()
set(PROTO_OUTPUTS)
foreach(PROTO ${PROTO_FILES})
  get_filename_component(PROTO_NAME "${PROTO}" NAME_WE)
  list(APPEND PROTO_OUTPUTS "${PROTO_OUT}/${PROTO_NAME}.pb.c" "${PROTO_OUT}/${PROTO_NAME}.pb.h")
endforeach()
add_custom_command(OUTPUT ${PROTO_OUTPUTS}
  COMMAND "${CMAKE_COMMAND}" -E make_directory "${PROTO_OUT}"
  COMMAND "${Python3_EXECUTABLE}" "${NANOPB}/generator/nanopb_generator.py"
          "-I${PROTO_DIR}" "-D${PROTO_OUT}" ${PROTO_FILES}
  DEPENDS ${PROTO_FILES} ${PROTO_OPTIONS} "${NANOPB}/generator/nanopb_generator.py"
  VERBATIM)
target_sources(h743_bringup.elf PRIVATE ${PROTO_OUTPUTS}
  "${NANOPB}/pb_common.c" "${NANOPB}/pb_decode.c" "${NANOPB}/pb_encode.c"
  "${ROOT}/targets/h743/usb/rpc_core.c" "${ROOT}/targets/h743/usb/rpc_transport.c" "${ROOT}/targets/h743/usb/rpc_clock.c"
  "${ROOT}/targets/h743/usb/dfu_boot.c")
target_include_directories(h743_bringup.elf PRIVATE "${PROTO_OUT}" "${NANOPB}")
target_compile_definitions(h743_bringup.elf PRIVATE H743_RPC=1 PB_ENABLE_MALLOC)
if(H743_SD)
  if(NOT EXISTS "${ROOT}/lib/mbedtls/library/md5.c")
    message(FATAL_ERROR "Initialize the lib/mbedtls submodule")
  endif()
  target_sources(h743_bringup.elf PRIVATE "${ROOT}/lib/mbedtls/library/md5.c" "${ROOT}/lib/mbedtls/library/platform_util.c")
  target_include_directories(h743_bringup.elf PRIVATE "${ROOT}/lib/mbedtls/include")
  set_source_files_properties("${ROOT}/lib/mbedtls/library/md5.c" "${ROOT}/lib/mbedtls/library/platform_util.c"
    PROPERTIES COMPILE_DEFINITIONS "MBEDTLS_CONFIG_FILE=\"mbedtls_h743_config.h\"")
endif()
