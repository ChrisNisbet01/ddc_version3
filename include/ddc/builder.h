#pragma once

#include "ddc/types.h"
#include "ddc/errors.h"
#include "ddc/registry.h"
#include "ddc/allocator.h"

typedef struct ddc_builder ddc_builder_t;
typedef struct ddc_object_ctx ddc_object_ctx_t;

ddc_builder_t *ddc_builder_create(ddc_allocator_t const *alloc);
void           ddc_builder_destroy(ddc_builder_t *builder);

ddc_error_t ddc_builder_add_object(
    ddc_builder_t   *builder,
    ddc_type_id_t    type_id,
    uint32_t         sequence,
    ddc_populate_fn  populate,
    void            *user_data);

ddc_error_t ddc_add_io(
    ddc_object_ctx_t *ctx,
    ddc_io_id_t       io_id,
    ddc_instance_t    instance,
    ddc_io_flags_t    flags);

void *ddc_add_config(
    ddc_object_ctx_t *ctx,
    size_t            size);

void *ddc_builder_build(
    ddc_builder_t *builder,
    size_t        *out_program_size,
    size_t        *out_state_size);

void ddc_builder_print(
    ddc_builder_t const *builder);

ddc_error_t ddc_builder_add_subroutine(
    ddc_builder_t  *builder,
    uint32_t        sub_id,
    void    const  *body_buffer,
    size_t          body_size);

ddc_error_t ddc_builder_load_subroutine(
    ddc_builder_t  *builder,
    uint32_t        sub_id,
    char    const  *file_path);
