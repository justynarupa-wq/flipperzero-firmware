#include "rpc_start.h"
#include <string.h>

void h743_rpc_start_reset(H743RpcStart* state) {
    state->length = 0;
    state->discard = false;
}

bool h743_rpc_start_feed(H743RpcStart* state, uint8_t byte) {
    static const char command[] = "start_rpc_session";
    if(byte == '\r' || byte == '\n') {
        const bool matched = !state->discard && state->length == sizeof(command) - 1 &&
                             memcmp(state->command, command, sizeof(command) - 1) == 0;
        h743_rpc_start_reset(state);
        return matched;
    }
    if(state->discard) return false;
    if(state->length == sizeof(state->command)) {
        state->discard = true;
        return false;
    }
    state->command[state->length++] = (char)byte;
    return false;
}
