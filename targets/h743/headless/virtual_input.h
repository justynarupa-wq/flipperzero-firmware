#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <input/input.h>
void h743_input_init(void);
bool h743_input_submit(InputKey key, InputType type);
void h743_input_reset(void);
