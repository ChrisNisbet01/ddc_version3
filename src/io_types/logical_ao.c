#include "ddc/registry.h"
#include "ddc/types.h"

#define MAX_COUNT 64

static int32_t ao_values[MAX_COUNT];

static int32_t
ao_read(void * io_ctx, ddc_instance_t instance)
{
    (void)io_ctx;
    if (instance >= MAX_COUNT)
        return 0;
    return ao_values[instance];
}

static void
ao_write(void * io_ctx, ddc_instance_t instance, int32_t value)
{
    (void)io_ctx;
    if (instance < MAX_COUNT)
        ao_values[instance] = value;
}

int32_t
ddc_logical_ao_get_value(size_t instance)
{
    if (instance >= MAX_COUNT)
        return 0;
    return ao_values[instance];
}

static ddc_io_type_t const AO_TYPE = {
    .io_id = 5,
    .name = "logical_analog_output",
    .read = ao_read,
    .write = ao_write,
    .count = MAX_COUNT,
    .io_ctx = NULL,
};

ddc_io_type_t const *
ddc_logical_ao_io_type(void)
{
    return &AO_TYPE;
}
