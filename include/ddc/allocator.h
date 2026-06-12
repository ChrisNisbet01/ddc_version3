#pragma once

#include <stddef.h>

typedef struct ddc_allocator
{
    void * (*alloc)(size_t size, void * user);
    void (*free)(void * ptr, void * user);
    void * user;
} ddc_allocator_t;

extern ddc_allocator_t const ddc_allocator_default;
