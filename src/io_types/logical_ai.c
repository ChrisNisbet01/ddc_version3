#include "ddc/registry.h"
#include "ddc/types.h"

#define MAX_COUNT 64

static int32_t ai_values[MAX_COUNT];

static int32_t
ai_read(void * io_ctx, ddc_instance_t instance)
{
    (void)io_ctx;
    if (instance >= MAX_COUNT)
        return 0;
    return ai_values[instance];
}

static void
ai_write(void * io_ctx, ddc_instance_t instance, int32_t value)
{
    (void)io_ctx;
    if (instance < MAX_COUNT)
        ai_values[instance] = value;
}

void
ddc_logical_ai_set_value(size_t instance, int32_t value)
{
    if (instance < MAX_COUNT)
        ai_values[instance] = value;
}

static ddc_io_type_t const AI_TYPE = {
    .io_id = 2,
    .name = "logical_analog_input",
    .read = ai_read,
    .write = ai_write,
    .count = MAX_COUNT,
    .io_ctx = NULL,
};

ddc_io_type_t const *
ddc_logical_ai_io_type(void)
{
    return &AI_TYPE;
}
