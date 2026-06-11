#include "ddc/builtin_types.h"
#include "ddc/builder.h"
#include "block_common.h"

enum { OFF_IDX, ON_IDX, CTRL_IDX, OUT_IDX, NUM_IO };

static void handler(
    ddc_block_header_t const *block,
    void                     *state,
    ddc_read_io_fn            read_io,
    ddc_write_io_fn           write_io,
    void                     *arg)
{
    (void)state;
    ddc_io_t const *io = block_io(block);
    int32_t control = read_io_value(read_io, arg, &io[CTRL_IDX]);
    int32_t out;

    if (control != 0)
        out = read_io_value(read_io, arg, &io[ON_IDX]);
    else
        out = read_io_value(read_io, arg, &io[OFF_IDX]);

    write_io_value(write_io, arg, &io[OUT_IDX], out);
}

static bool populate(
    ddc_object_ctx_t *ctx,
    void             *user_data)
{
    (void)user_data;
    ddc_add_io(ctx, 2, 0, DDC_IO_FLAG_NONE);
    ddc_add_io(ctx, 2, 0, DDC_IO_FLAG_NONE);
    ddc_add_io(ctx, 3, 0, DDC_IO_FLAG_NONE);
    ddc_add_io(ctx, 5, 0, DDC_IO_FLAG_NONE);
    return true;
}

static ddc_block_type_t const TYPE = {
    .type_id    = DDC_TYPE_SWITCH,
    .name       = "switch",
    .num_io     = NUM_IO,
    .state_size = 0,
    .handler    = handler,
    .init       = NULL,
    .populate   = populate,
};

ddc_error_t ddc_register_switch(void)
{
    return ddc_register_block_type(&TYPE);
}
