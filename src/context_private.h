#pragma once

#include "ddc/context.h"
#include "ddc/allocator.h"

struct ddc_context
{
    ddc_allocator_t alloc;
    uint8_t const  *program_base;
    size_t          program_size;
    uint8_t        *state_base;
    size_t          state_size;
    ddc_error_t     error;
    int             exit_code;
};
