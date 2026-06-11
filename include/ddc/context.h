#pragma once

#include "ddc/types.h"
#include "ddc/errors.h"
#include "ddc/allocator.h"
#include "ddc/registry.h"

typedef struct ddc_context ddc_context_t;

ddc_context_t *ddc_context_create(ddc_allocator_t const *alloc);
void           ddc_context_destroy(ddc_context_t *ctx);

ddc_error_t ddc_init(
    ddc_context_t  *ctx,
    void    const  *program_buffer,
    size_t          program_size);

ddc_error_t ddc_init_static(
    ddc_context_t  *ctx,
    void    const  *program_buffer,
    size_t          program_size,
    void           *state_buffer,
    size_t          state_buffer_size);

void ddc_program_run(
    ddc_context_t   *ctx,
    ddc_read_io_fn   read_io,
    ddc_write_io_fn  write_io,
    void            *io_arg);

ddc_error_t ddc_error_get(ddc_context_t const *ctx);
void        ddc_error_set(ddc_context_t *ctx, ddc_error_t err);
