#include "block_common.h"
#include "ddc/builtin_types.h"
#include "ddc/registry.h"

enum
{
    IN_IDX,
    PRESET_IDX,
    OUT_IDX,
    NUM_IO
};

typedef struct
{
    int32_t count;
    int32_t prev_in;
} counter_state_t;

static void
handler(ddc_block_header_t const * block, void * state, ddc_read_io_fn read_io, ddc_write_io_fn write_io, void * arg)
{
    ddc_io_t const * io = block_io(block);
    int32_t input = read_io_value(read_io, arg, &io[IN_IDX]);
    int32_t preset = read_io_value(read_io, arg, &io[PRESET_IDX]);
    counter_state_t * counter_state = (counter_state_t *)state;

    if (counter_state->prev_in == 0 && input != 0)
    {
        counter_state->count++;
        if (counter_state->count >= preset)
        {
            write_io_value(write_io, arg, &io[OUT_IDX], 1);
            counter_state->count = 0;
        }
        else
        {
            write_io_value(write_io, arg, &io[OUT_IDX], 0);
        }
    }
    counter_state->prev_in = input;
}

static bool
init(ddc_block_header_t * block, void * state, ddc_read_io_fn init_io)
{
    (void)block;
    (void)init_io;
    counter_state_t * counter_state = (counter_state_t *)state;
    counter_state->count = 0;
    counter_state->prev_in = 0;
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
    .type_id = DDC_TYPE_COUNTER,
    .name = "counter",
    .num_io = NUM_IO,
    .state_size = sizeof(counter_state_t),
    .handler = handler,
    .init = init,
    .populate = populate,
};

ddc_block_type_t const *
ddc_block_type_counter(void)
{
    return &type;
}

ddc_error_t
ddc_register_counter(void)
{
    return ddc_register_block_type(&type);
}
