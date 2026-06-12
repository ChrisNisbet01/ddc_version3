#include "ddc/registry.h"
#include "ddc/types.h"

static int32_t branch_values[DDC_BRANCH_COUNT];

static int32_t
branch_read(void * io_ctx, ddc_instance_t instance)
{
    (void)io_ctx;
    if (instance >= DDC_BRANCH_COUNT)
        return 0;
    return branch_values[instance];
}

static void
branch_write(void * io_ctx, ddc_instance_t instance, int32_t value)
{
    (void)io_ctx;
    if (instance < DDC_BRANCH_COUNT)
        branch_values[instance] = value;
}

static ddc_io_type_t const BRANCH_TYPE = {
    .io_id = 1,
    .name = "branch",
    .read = branch_read,
    .write = branch_write,
    .count = DDC_BRANCH_COUNT,
    .io_ctx = NULL,
};

ddc_io_type_t const *
ddc_branch_io_type(void)
{
    return &BRANCH_TYPE;
}
