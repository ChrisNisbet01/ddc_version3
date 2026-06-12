#include "ddc/registry.h"
#include "ddc/types.h"

#define MAX_COUNT 64

static int32_t di_values[MAX_COUNT];

static int32_t
di_read(void * io_ctx, ddc_instance_t instance)
{
    (void)io_ctx;
    if (instance >= MAX_COUNT)
        return 0;
    return di_values[instance];
}

static void
di_write(void * io_ctx, ddc_instance_t instance, int32_t value)
{
    (void)io_ctx;
    if (instance < MAX_COUNT)
        di_values[instance] = value;
}

void
ddc_logical_di_set_value(size_t instance, int32_t value)
{
    if (instance < MAX_COUNT)
        di_values[instance] = value;
}

static ddc_io_type_t const DI_TYPE = {
    .io_id = 3,
    .name = "logical_digital_input",
    .read = di_read,
    .write = di_write,
    .count = MAX_COUNT,
    .io_ctx = NULL,
};

ddc_io_type_t const *
ddc_logical_di_io_type(void)
{
    return &DI_TYPE;
}
