#include "ddc/builtin_types.h"
#include "ddc/builder.h"
#include "block_common.h"

enum { IN_IDX, DIV_IDX, OUT_IDX, NUM_IO };

static int isin_S4(int x)
{
    int c, y;
    static const int qN = 13, qA = 12, B = 19900, C = 3516;
    c = x << (30 - qN);
    x -= 1 << qN;
    x = x << (31 - qN);
    x = x >> (31 - qN);
    x = x * x >> (2 * qN - 14);
    y = B - (x * C >> 14);
    y = (1 << qA) - (x * y >> 16);
    return c >= 0 ? y : -y;
}

static int do_sine_approx(int angle, int divisor, int do_cosine)
{
    int result;
    if (divisor < 1) divisor = 1;
    angle = (angle * 91) / divisor;
    if (do_cosine) angle += 8192;
    result = isin_S4(angle);
    if (result < 0)
        result = ((result * 1000) - 2048) >> 12;
    else
        result = ((result * 1000) + 2048) >> 12;
    return result;
}

static void handler(
    ddc_block_header_t const *block,
    void                     *state,
    ddc_read_io_fn            read_io,
    ddc_write_io_fn           write_io,
    void                     *arg)
{
    (void)state;
    ddc_io_t const *io = block_io(block);
    int32_t in  = read_io_value(read_io, arg, &io[IN_IDX]);
    int32_t div = read_io_value(read_io, arg, &io[DIV_IDX]);
    int32_t out = do_sine_approx(in, div, block->type_id == DDC_TYPE_COSINE);
    write_io_value(write_io, arg, &io[OUT_IDX], out);
}

static bool populate(
    ddc_object_ctx_t *ctx,
    void             *user_data)
{
    (void)user_data;
    ddc_add_io(ctx, 2, 0, DDC_IO_FLAG_NONE);
    ddc_add_io(ctx, 2, 0, DDC_IO_FLAG_NONE);
    ddc_add_io(ctx, 5, 0, DDC_IO_FLAG_NONE);
    return true;
}

static ddc_block_type_t const SINE_TYPE = {
    .type_id    = DDC_TYPE_SINE,
    .name       = "sine",
    .num_io     = NUM_IO,
    .state_size = 0,
    .handler    = handler,
    .init       = NULL,
    .populate   = populate,
};

static ddc_block_type_t const COSINE_TYPE = {
    .type_id    = DDC_TYPE_COSINE,
    .name       = "cosine",
    .num_io     = NUM_IO,
    .state_size = 0,
    .handler    = handler,
    .init       = NULL,
    .populate   = populate,
};

ddc_error_t ddc_register_sine(void)
{
    ddc_error_t err = ddc_register_block_type(&SINE_TYPE);
    if (err) return err;
    return ddc_register_block_type(&COSINE_TYPE);
}
