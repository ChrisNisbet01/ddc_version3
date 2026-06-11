#pragma once

#include "ddc/types.h"
#include "ddc/errors.h"

typedef int32_t (*ddc_read_io_fn)(void *arg, ddc_io_t const *io);
typedef void    (*ddc_write_io_fn)(void *arg, ddc_io_t const *io, int32_t value);

typedef void (*ddc_handler_fn)(
    ddc_block_header_t const *block,
    void                     *state,
    ddc_read_io_fn            read_io,
    ddc_write_io_fn           write_io,
    void                     *arg);

typedef bool (*ddc_init_fn)(
    ddc_block_header_t *block,
    void               *state,
    ddc_read_io_fn      init_io);

struct ddc_object_ctx;

typedef bool (*ddc_populate_fn)(
    struct ddc_object_ctx *ctx,
    void                  *user_data);

typedef struct ddc_block_type
{
    ddc_type_id_t  type_id;
    char const    *name;
    uint8_t        num_io;
    size_t         state_size;
    ddc_handler_fn handler;
    ddc_init_fn    init;
    ddc_populate_fn populate;
} ddc_block_type_t;

typedef int32_t (*ddc_io_read_fn)(void *io_ctx, ddc_instance_t instance);
typedef void    (*ddc_io_write_fn)(void *io_ctx, ddc_instance_t instance, int32_t value);

typedef struct ddc_io_type
{
    ddc_io_id_t      io_id;
    char const      *name;
    ddc_io_read_fn   read;
    ddc_io_write_fn  write;
    size_t           count;
    void            *io_ctx;
} ddc_io_type_t;

ddc_error_t ddc_register_block_type(ddc_block_type_t const *type);
ddc_block_type_t const *ddc_find_block_type(ddc_type_id_t type_id);
size_t ddc_block_type_count(void);

ddc_error_t ddc_register_io_type(ddc_io_type_t const *type);
ddc_io_type_t const *ddc_find_io_type(ddc_io_id_t io_id);
size_t ddc_io_type_count(void);

void ddc_register_builtin_block_types(void);
void ddc_register_builtin_io_types(void);
