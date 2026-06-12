#include "ddc/registry.h"
#include "ddc/types.h"

static int32_t
constant_read(void * io_ctx, ddc_instance_t instance)
{
    (void)io_ctx;
    return (int32_t)instance;
}

static void
constant_write(void * io_ctx, ddc_instance_t instance, int32_t value)
{
    (void)io_ctx;
    (void)instance;
    (void)value;
}

static ddc_io_type_t const CONSTANT_TYPE = {
    .io_id = 0,
    .name = "constant",
    .read = constant_read,
    .write = constant_write,
    .count = 0,
    .io_ctx = NULL,
};

ddc_io_type_t const *
ddc_constant_io_type(void)
{
    return &CONSTANT_TYPE;
}
