#pragma once
#include <stdint.h>
#include <stddef.h>
#define MALLOC_CAP_DEFAULT 0U
#define MALLOC_CAP_SPIRAM (1U << 0)
#define MALLOC_CAP_8BIT (1U << 1)
#define MALLOC_CAP_32BIT (1U << 2)
#define MALLOC_CAP_EXEC (1U << 3)
