#pragma once
#include "rpc_start.h"
#ifdef H743_SD
#include <mbedtls/md5.h>
#endif

typedef struct {
    H743RpcStart start;
    bool active;
    bool dfu_requested;
    bool read_active;
    uint32_t read_command;
    bool list_active;
    uint32_t list_command;
    bool md5_active;
    uint32_t md5_command;
#ifdef H743_SD
    mbedtls_md5_context md5;
#endif
    uint32_t expected;
    unsigned prefix_length;
    size_t frame_length;
    uint8_t frame[512];
    size_t output_length;
    uint8_t output[1024];
} H743RpcTransport;

void h743_rpc_transport_reset(H743RpcTransport* transport);
void h743_rpc_transport_abort(H743RpcTransport* transport);
bool h743_rpc_transport_pump(H743RpcTransport* transport);
/* False invalidates the session; caller must close or reset the USB transport. */
bool h743_rpc_transport_feed(H743RpcTransport* transport, const uint8_t* data, size_t size);
