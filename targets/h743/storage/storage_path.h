#pragma once
#include <stdbool.h>
#include <stddef.h>
/* Map an absolute /ext path into FatFs drive 0. */
bool h743_storage_path(const char* path, char* output, size_t capacity);
