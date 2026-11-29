#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Process exactly one complete, length-delimited protobuf message. */
bool h743_rpc_process(const uint8_t* input, size_t input_size, uint8_t* output,
                      size_t output_capacity, size_t* output_size, bool* close_session,
                      bool* enter_dfu);
