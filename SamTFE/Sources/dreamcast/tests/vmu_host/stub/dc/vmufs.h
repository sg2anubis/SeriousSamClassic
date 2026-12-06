#pragma once
#include <dc/maple.h>
#define VMUFS_OVERWRITE 1
int vmufs_write(maple_device_t*, const char*, void*, int, int); int vmufs_read(maple_device_t*, const char*, void**, int*); int vmufs_free_blocks(maple_device_t*);
