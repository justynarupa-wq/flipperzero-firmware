#include "rpc_start.h"
#include <assert.h>
#include <string.h>

static unsigned feed(H743RpcStart* state, const char* data) {
    unsigned matches = 0;
    for(size_t i = 0; i < strlen(data); ++i) matches += h743_rpc_start_feed(state, data[i]);
    return matches;
}

int main(void) {
    H743RpcStart state = {0};
    assert(feed(&state, "start_rpc_") == 0);
    assert(feed(&state, "session\r") == 1);
    assert(feed(&state, "\nstart_rpc_session\n") == 1);
    assert(feed(&state, "xstart_rpc_session\rstart_rpc_sessionx\r") == 0);
    assert(feed(&state, "123456789012345678901234567890123start_rpc_session\r") == 0);
    assert(feed(&state, "start_rpc_session\r") == 1);
    assert(feed(&state, "start_rpc_") == 0);
    h743_rpc_start_reset(&state);
    assert(feed(&state, "session\r") == 0);
    return 0;
}
