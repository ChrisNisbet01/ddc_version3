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
handler(ddc_block_header_t const * block, void * state, ddc_read_io_fn read_io, ddc_write_io_fn write_io, void * arg)
{
    ddc_io_t const * io = block_io(block);
    int32_t in1 = read_io_value(read_io, arg, &io[IN1_IDX]);
    int32_t in2 = read_io_value(read_io, arg, &io[IN2_IDX]);
    int32_t out = (in1 && in2) ? 1 : 0;
    write_io_value(write_io, arg, &io[OUT_IDX], out);
}

static bool
init(ddc_block_header_t * block, void * state, ddc_read_io_fn init_io)
{
    (void)block;
    (void)state;
    (void)init_io;
    return true;
}

static bool
populate(ddc_object_ctx_t * ctx, void * user_data)
{
    (void)user_data;
    return ddc_add_io(ctx, 0, 0, DDC_IO_FLAG_NONE) == DDC_ERROR_NONE
           && ddc_add_io(ctx, 0, 0, DDC_IO_FLAG_NONE) == DDC_ERROR_NONE
           && ddc_add_io(ctx, 0, 0, DDC_IO_FLAG_NONE) == DDC_ERROR_NONE;
}

static ddc_block_type_t const type = {
    .type_id = DDC_TYPE_TWO_IN_AND,
    .name = "two_input_and",
    .num_io = NUM_IO,
    .state_size = 0,
    .handler = handler,
    .init = init,
    .populate = populate,
};

ddc_block_type_t const *
ddc_block_type_two_input_and(void)
{
    return &type;
}

ddc_error_t
ddc_register_two_input_and(void)
{
    return ddc_register_block_type(&type);
}
