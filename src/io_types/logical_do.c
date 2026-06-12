#include "ddc/registry.h"
#include "ddc/types.h"

#define MAX_COUNT 64

static int32_t do_values[MAX_COUNT];

static int32_t
do_read(void * io_ctx, ddc_instance_t instance)
{
    (void)io_ctx;
    if (instance >= MAX_COUNT)
        return 0;
    return do_values[instance];
}

static void
do_write(void * io_ctx, ddc_instance_t instance, int32_t value)
{
    (void)io_ctx;
    if (instance < MAX_COUNT)
        do_values[instance] = value;
}

int32_t
ddc_logical_do_get_value(size_t instance)
{
    if (instance >= MAX_COUNT)
        return 0;
    return do_values[instance];
}

static ddc_io_type_t const DO_TYPE = {
    .io_id = 4,
    .name = "logical_digital_output",
    .read = do_read,
    .write = do_write,
    .count = MAX_COUNT,
    .io_ctx = NULL,
};

ddc_io_type_t const *
ddc_logical_do_io_type(void)
{
    return &DO_TYPE;
}
