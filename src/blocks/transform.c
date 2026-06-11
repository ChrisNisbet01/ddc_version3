#include "ddc/builtin_types.h"
#include "ddc/builder.h"
#include "block_common.h"

enum { IN_IDX, OUT_IDX, NUM_IO };

static void handler(
    ddc_block_header_t const *block,
    void                     *state,
    ddc_read_io_fn            read_io,
    ddc_write_io_fn           write_io,
    void                     *arg)
{
    (void)state;
    ddc_io_t const *io = block_io(block);
    int32_t in = read_io_value(read_io, arg, &io[IN_IDX]);
    int32_t out;

    switch (block->type_id) {
    case DDC_TYPE_TRANSFORM:
        out = (in * 25) / 256;
        break;
    case DDC_TYPE_TRANSFORM2:
        out = (in * 250) / 256;
        break;
    default:
        out = 0;
        break;
    }
    write_io_value(write_io, arg, &io[OUT_IDX], out);
}

static bool populate(
    ddc_object_ctx_t *ctx,
    void             *user_data)
{
    (void)user_data;
    ddc_add_io(ctx, 2, 0, DDC_IO_FLAG_NONE);
    ddc_add_io(ctx, 5, 0, DDC_IO_FLAG_NONE);
    return true;
}

static ddc_block_type_t const XFORM_TYPE = {
    .type_id    = DDC_TYPE_TRANSFORM,
    .name       = "transform",
    .num_io     = NUM_IO,
    .state_size = 0,
    .handler    = handler,
    .init       = NULL,
    .populate   = populate,
};

static ddc_block_type_t const XFORM2_TYPE = {
    .type_id    = DDC_TYPE_TRANSFORM2,
    .name       = "transform2",
    .num_io     = NUM_IO,
    .state_size = 0,
    .handler    = handler,
    .init       = NULL,
    .populate   = populate,
};

ddc_error_t ddc_register_transform(void)
{
    ddc_error_t err = ddc_register_block_type(&XFORM_TYPE);
    if (err) return err;
    return ddc_register_block_type(&XFORM2_TYPE);
}
