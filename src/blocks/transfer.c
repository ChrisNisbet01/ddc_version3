#include "ddc/builtin_types.h"
#include "ddc/builder.h"
#include "block_common.h"

enum { IN_IDX, OUT_IDX, NUM_IO };
enum { GIN_IDX, GCTRL_IDX, GOUT_IDX, NUM_GIO };

static void transfer_handler(
    ddc_block_header_t const *block,
    void                     *state,
    ddc_read_io_fn            read_io,
    ddc_write_io_fn           write_io,
    void                     *arg)
{
    (void)state;
    ddc_io_t const *io = block_io(block);
    int32_t in = read_io_value(read_io, arg, &io[IN_IDX]);
    write_io_value(write_io, arg, &io[OUT_IDX], in);
}

static void gated_handler(
    ddc_block_header_t const *block,
    void                     *state,
    ddc_read_io_fn            read_io,
    ddc_write_io_fn           write_io,
    void                     *arg)
{
    (void)state;
    ddc_io_t const *io = block_io(block);
    int32_t ctrl = read_io_value(read_io, arg, &io[GCTRL_IDX]);
    if (ctrl != 0) {
        int32_t in = read_io_value(read_io, arg, &io[GIN_IDX]);
        write_io_value(write_io, arg, &io[GOUT_IDX], in);
    }
}

static bool populate_transfer(
    ddc_object_ctx_t *ctx,
    void             *user_data)
{
    (void)user_data;
    ddc_add_io(ctx, 2, 0, DDC_IO_FLAG_NONE);
    ddc_add_io(ctx, 5, 0, DDC_IO_FLAG_NONE);
    return true;
}

static bool populate_gated(
    ddc_object_ctx_t *ctx,
    void             *user_data)
{
    (void)user_data;
    ddc_add_io(ctx, 2, 0, DDC_IO_FLAG_NONE);
    ddc_add_io(ctx, 3, 0, DDC_IO_FLAG_NONE);
    ddc_add_io(ctx, 5, 0, DDC_IO_FLAG_NONE);
    return true;
}

static ddc_block_type_t const XFER_TYPE = {
    .type_id    = DDC_TYPE_TRANSFER,
    .name       = "transfer",
    .num_io     = NUM_IO,
    .state_size = 0,
    .handler    = transfer_handler,
    .init       = NULL,
    .populate   = populate_transfer,
};

static ddc_block_type_t const GXFER_TYPE = {
    .type_id    = DDC_TYPE_GATED_TRANSFER,
    .name       = "gated_transfer",
    .num_io     = NUM_GIO,
    .state_size = 0,
    .handler    = gated_handler,
    .init       = NULL,
    .populate   = populate_gated,
};

ddc_error_t ddc_register_transfer(void)
{
    ddc_error_t err = ddc_register_block_type(&XFER_TYPE);
    if (err) return err;
    return ddc_register_block_type(&GXFER_TYPE);
}
