#pragma once
#include <stdint.h>
/* Input ABI only; no fictitious physical keys or radio HAL. */
typedef enum {
    InputKeyUp, InputKeyDown, InputKeyRight, InputKeyLeft,
    InputKeyOk, InputKeyBack, InputKeyMAX
} InputKey;

typedef enum {
    LightRed = (1 << 0),
    LightGreen = (1 << 1),
    LightBlue = (1 << 2),
    LightBacklight = (1 << 3),
} Light;
