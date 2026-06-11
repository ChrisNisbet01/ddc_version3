#include "ddc/builtin_types.h"
#include "ddc/allocator.h"
#include "ddc/builder.h"
#include "block_common.h"

static void handler(
    ddc_block_header_t const *block,
    void                     *state,
    ddc_read_io_fn            read_io,
    ddc_write_io_fn           write_io,
    void                     *arg)
{
    (void)state;
    ddc_io_t const *io = block_io(block);

    int32_t in1 = read_io_value(read_io, arg, &io[0]);
    int32_t in2 = read_io_value(read_io, arg, &io[1]);
    int32_t in3 = read_io_value(read_io, arg, &io[2]);
    int32_t in4 = read_io_value(read_io, arg, &io[3]);

    int32_t out = in1;
    if (in2 < out) out = in2;
    if (in3 < out) out = in3;
    if (in4 < out) out = in4;

    write_io_value(write_io, arg, &io[4], out);
}

static bool populate(
    ddc_object_ctx_t *ctx,
    void             *user_data)
{
    (void)user_data;
    ddc_add_io(ctx, 1, 0, 0);
    ddc_add_io(ctx, 1, 0, 0);
    ddc_add_io(ctx, 1, 0, 0);
    ddc_add_io(ctx, 1, 0, 0);
    ddc_add_io(ctx, 1, 0, 0);
    return true;
}

static ddc_block_type_t const TYPE = {
    .type_id    = DDC_TYPE_FOUR_IN_MIN,
    .name       = "four_input_min",
    .num_io     = 5,
    .state_size = 0,
    .handler    = handler,
    .init       = NULL,
    .populate   = populate,
};

ddc_error_t ddc_register_four_input_min(void)
{
    return ddc_register_block_type(&TYPE);
}
