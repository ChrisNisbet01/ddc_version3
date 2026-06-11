#include "ddc/builtin_types.h"
#include "ddc/builder.h"
#include "block_common.h"

enum { IN_IDX, RESET_IDX, STEP_IDX, COUNT_IDX, NUM_IO };

static void handler(
    ddc_block_header_t const *block,
    void                     *state,
    ddc_read_io_fn            read_io,
    ddc_write_io_fn           write_io,
    void                     *arg)
{
    ddc_io_t const *io = block_io(block);
    int32_t reset = read_io_value(read_io, arg, &io[RESET_IDX]);
    int32_t *count = state_ptr(state, 0);

    if (reset != 0) {
        *count = 0;
    } else {
        int32_t input = read_io_value(read_io, arg, &io[IN_IDX]);
        if (input != 0) {
            int32_t step = read_io_value(read_io, arg, &io[STEP_IDX]);
            *count += step;
        }
    }
    write_io_value(write_io, arg, &io[COUNT_IDX], *count);
}

static bool populate(
    ddc_object_ctx_t *ctx,
    void             *user_data)
{
    (void)user_data;
    ddc_add_io(ctx, 3, 0, DDC_IO_FLAG_NONE);
    ddc_add_io(ctx, 3, 0, DDC_IO_FLAG_NONE);
    ddc_add_io(ctx, 2, 0, DDC_IO_FLAG_NONE);
    ddc_add_io(ctx, 5, 0, DDC_IO_FLAG_NONE);
    return true;
}

static ddc_block_type_t const TYPE = {
    .type_id    = DDC_TYPE_STEP,
    .name       = "step",
    .num_io     = NUM_IO,
    .state_size = sizeof(int32_t),
    .handler    = handler,
    .init       = NULL,
    .populate   = populate,
};

ddc_error_t ddc_register_step(void)
{
    return ddc_register_block_type(&TYPE);
}
