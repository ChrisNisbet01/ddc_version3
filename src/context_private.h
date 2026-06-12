#pragma once

#include "ddc/context.h"
#include "ddc/allocator.h"
#include "ddc/types.h"

struct ddc_call_frame
{
    uint8_t const *ret_prog;
    uint8_t       *ret_state;
    uint8_t const *body_end;
    ddc_io_t       param_map[DDC_MAX_IO_PARAMS];
    uint8_t        param_count;
};

struct ddc_context
{
    ddc_allocator_t alloc;
    uint8_t const  *program_base;
    size_t          program_size;
    uint8_t        *state_base;
    size_t          state_size;
    ddc_error_t     error;
    int             exit_code;

    uint8_t        *state_stack;
    size_t          state_stack_size;
    size_t          max_sub_state;
    struct ddc_call_frame frame_stack[DDC_MAX_CALL_DEPTH];
    size_t          frame_depth;

    struct {
        uint8_t const *block_start;
        uint8_t const *body_end;
    } sub_bodies[DDC_MAX_SUBROUTINES];
    size_t          sub_count;
};

typedef struct ddc_call_config
{
    uint32_t  sub_id;
    uint8_t   num_params;
    ddc_io_t  params[];
} ddc_call_config_t;
