#include "ddc/builtin_types.h"
#include "ddc/builder.h"
#include "block_common.h"

enum { PLUS_IDX, MINUS_IDX, DEADBAND_IDX, OUT_IDX, NUM_IO };

static void handler(
    ddc_block_header_t const *block,
    void                     *state,
    ddc_read_io_fn            read_io,
    ddc_write_io_fn           write_io,
    void                     *arg)
{
    ddc_io_t const *io  = block_io(block);
    int32_t         plus = read_io_value(read_io, arg, &io[PLUS_IDX]);
    int32_t         minus = read_io_value(read_io, arg, &io[MINUS_IDX]);
    int32_t        *saved_out = state_ptr(state, 0);
    int32_t         out;

    if (*saved_out == 0) {
        out = (plus > minus) ? 1 : 0;
    } else {
        int32_t deadband = read_io_value(read_io, arg, &io[DEADBAND_IDX]);
        out = (plus <= minus - deadband) ? 0 : 1;
    }
    *saved_out = out;
    write_io_value(write_io, arg, &io[OUT_IDX], out);
}

static bool populate(
    ddc_object_ctx_t *ctx,
    void             *user_data)
{
    (void)user_data;
    ddc_add_io(ctx, 2, 0, DDC_IO_FLAG_NONE);
    ddc_add_io(ctx, 2, 0, DDC_IO_FLAG_NONE);
    ddc_add_io(ctx, 2, 0, DDC_IO_FLAG_NONE);
    ddc_add_io(ctx, 5, 0, DDC_IO_FLAG_NONE);
    return true;
}

static ddc_block_type_t const TYPE = {
    .type_id    = DDC_TYPE_COMPARATOR,
    .name       = "comparator",
    .num_io     = NUM_IO,
    .state_size = sizeof(int32_t),
    .handler    = handler,
    .init       = NULL,
    .populate   = populate,
};

ddc_error_t ddc_register_comparator(void)
{
    return ddc_register_block_type(&TYPE);
}
