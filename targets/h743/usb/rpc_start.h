#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Incremental CLI command matcher. Reset it on disconnect or session end. */
typedef struct {
    size_t length;
    bool discard;
    char command[32];
} H743RpcStart;

void h743_rpc_start_reset(H743RpcStart* state);
bool h743_rpc_start_feed(H743RpcStart* state, uint8_t byte);
