#pragma once
#include <stdbool.h>
#include <system.pb.h>
bool h743_rpc_clock_read(PB_System_DateTime* result);
bool h743_rpc_clock_write(const PB_System_DateTime* value);
