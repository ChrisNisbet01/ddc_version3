#include "ddc/builtin_types.h"
#include "ddc/builder.h"
#include "block_common.h"

enum { IN_IDX, ROUND_IDX, OUT_IDX, NUM_IO };

struct int_sqrt { unsigned int sqrt; unsigned int frac; };

static void usqrt(unsigned long x, struct int_sqrt *q)
{
    unsigned long a = 0, r = 0, e;
    int i;
    for (i = 0; i < 17; i++) {
        r = (r << 2) + ((x >> 30) & 3); x <<= 2;
        a <<= 1;
        e = (a << 1) | 1;
        if (r >= e) { r -= e; a |= 1; }
    }
    q->frac = a & 1;
    q->sqrt = a >> 1;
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
    int32_t input = read_io_value(read_io, arg, &io[IN_IDX]);
    int32_t round = read_io_value(read_io, arg, &io[ROUND_IDX]);
    int32_t out;

    if (input <= 0) {
        out = 0;
    } else {
        struct int_sqrt sq;
        usqrt((unsigned long)input, &sq);
        out = (int32_t)sq.sqrt;
        if (round && sq.frac) out++;
    }
    write_io_value(write_io, arg, &io[OUT_IDX], out);
}

static bool populate(
    ddc_object_ctx_t *ctx,
    void             *user_data)
{
    (void)user_data;
    ddc_add_io(ctx, 2, 0, DDC_IO_FLAG_NONE);
    ddc_add_io(ctx, 3, 0, DDC_IO_FLAG_NONE);
    ddc_add_io(ctx, 5, 0, DDC_IO_FLAG_NONE);
    return true;
}

static ddc_block_type_t const TYPE = {
    .type_id    = DDC_TYPE_SQUARE_ROOT,
    .name       = "square_root",
    .num_io     = NUM_IO,
    .state_size = 0,
    .handler    = handler,
    .init       = NULL,
    .populate   = populate,
};

ddc_error_t ddc_register_square_root(void)
{
    return ddc_register_block_type(&TYPE);
}
