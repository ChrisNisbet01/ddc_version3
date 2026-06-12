#include "block_common.h"
#include "ddc/builtin_types.h"
#include "ddc/registry.h"

enum
{
    IN1_IDX,
    IN2_IDX,
    OUT_IDX,
    NUM_IO
};

static void
logical_handler(
    ddc_block_header_t const * block, void * state, ddc_read_io_fn read_io, ddc_write_io_fn write_io, void * arg
)
{
    (void)state;
    ddc_io_t const * io = block_io(block);
    int32_t in1 = read_io_value(read_io, arg, &io[IN1_IDX]);
    int32_t in2 = read_io_value(read_io, arg, &io[IN2_IDX]);
    int32_t out = ((in1 || in2) && !(in1 && in2)) ? 1 : 0;
    write_io_value(write_io, arg, &io[OUT_IDX], out);
}

static bool
logical_init(ddc_block_header_t * block, void * state, ddc_read_io_fn init_io)
{
    (void)block;
    (void)state;
    (void)init_io;
    return true;
}

static bool
logical_populate(ddc_object_ctx_t * ctx, void * user_data)
{
    (void)user_data;
    return ddc_add_io(ctx, 0, 0, DDC_IO_FLAG_NONE) == DDC_ERROR_NONE
           && ddc_add_io(ctx, 0, 0, DDC_IO_FLAG_NONE) == DDC_ERROR_NONE
           && ddc_add_io(ctx, 0, 0, DDC_IO_FLAG_NONE) == DDC_ERROR_NONE;
}

static ddc_block_type_t const logical_type = {
    .type_id = DDC_TYPE_XOR,
    .name = "xor",
    .num_io = NUM_IO,
    .state_size = 0,
    .handler = logical_handler,
    .init = logical_init,
    .populate = logical_populate,
};

ddc_block_type_t const *
ddc_block_type_xor(void)
{
    return &logical_type;
}

static void
bitwise_handler(
    ddc_block_header_t const * block, void * state, ddc_read_io_fn read_io, ddc_write_io_fn write_io, void * arg
)
{
    (void)state;
    ddc_io_t const * io = block_io(block);
    int32_t in1 = read_io_value(read_io, arg, &io[IN1_IDX]);
    int32_t in2 = read_io_value(read_io, arg, &io[IN2_IDX]);
    write_io_value(write_io, arg, &io[OUT_IDX], in1 ^ in2);
}

static bool
bitwise_init(ddc_block_header_t * block, void * state, ddc_read_io_fn init_io)
{
    (void)block;
    (void)state;
    (void)init_io;
    return true;
}

static bool
bitwise_populate(ddc_object_ctx_t * ctx, void * user_data)
{
    (void)user_data;
    return ddc_add_io(ctx, 0, 0, DDC_IO_FLAG_NONE) == DDC_ERROR_NONE
           && ddc_add_io(ctx, 0, 0, DDC_IO_FLAG_NONE) == DDC_ERROR_NONE
           && ddc_add_io(ctx, 0, 0, DDC_IO_FLAG_NONE) == DDC_ERROR_NONE;
}

static ddc_block_type_t const bitwise_type = {
    .type_id = DDC_TYPE_BITWISE_XOR,
    .name = "bitwise_xor",
    .num_io = NUM_IO,
    .state_size = 0,
    .handler = bitwise_handler,
    .init = bitwise_init,
    .populate = bitwise_populate,
};

ddc_block_type_t const *
ddc_block_type_bitwise_xor(void)
{
    return &bitwise_type;
}

ddc_error_t
ddc_register_xor(void)
{
    ddc_error_t err = ddc_register_block_type(&logical_type);
    if (err != DDC_ERROR_NONE) return err;
    return ddc_register_block_type(&bitwise_type);
}
