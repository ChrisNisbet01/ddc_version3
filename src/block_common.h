#pragma once

#include "ddc/types.h"
#include "ddc/registry.h"
#include "ddc/builder.h"

typedef struct ddc_object_ctx ddc_object_ctx_t;

static inline ddc_io_t const *block_io(ddc_block_header_t const *block)
{
    return (ddc_io_t const *)(block + 1);
}

static inline int32_t apply_io_flags(int32_t value, ddc_io_flags_t flags)
{
    if (flags & DDC_IO_FLAG_NOT)
        value = (value != 0) ? 0 : 1;
    if (flags & DDC_IO_FLAG_NEGATE)
        value = -value;
    return value;
}

static inline int32_t read_io_value(
    ddc_read_io_fn  read_io,
    void           *arg,
    ddc_io_t const *io)
{
    return apply_io_flags(read_io(arg, io), io->flags);
}

static inline void write_io_value(
    ddc_write_io_fn  write_io,
    void            *arg,
    ddc_io_t const  *io,
    int32_t          value)
{
    write_io(arg, io, apply_io_flags(value, io->flags));
}

static inline int32_t *state_ptr(void *state, size_t offset)
{
    return (int32_t *)((uint8_t *)state + offset);
}
