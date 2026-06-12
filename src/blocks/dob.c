#include "block_common.h"
#include "ddc/builtin_types.h"
#include "ddc/registry.h"

enum
{
    IN_IDX,
    DELAY_IDX,
    OUT_IDX,
    NUM_IO
};

typedef struct
{
    int32_t elapsed;
    int32_t trig;
} dob_state_t;

static void
handler(ddc_block_header_t const * block, void * state, ddc_read_io_fn read_io, ddc_write_io_fn write_io, void * arg)
{
    ddc_io_t const * io = block_io(block);
    int32_t input = read_io_value(read_io, arg, &io[IN_IDX]);
    int32_t delay = read_io_value(read_io, arg, &io[DELAY_IDX]);
    dob_state_t * dob_state = (dob_state_t *)state;

    if (!input)
    {
        if (dob_state->trig != 0)
        {
            dob_state->elapsed = 0;
        }
        if (dob_state->elapsed < delay)
        {
            dob_state->elapsed++;
        }
        write_io_value(write_io, arg, &io[OUT_IDX], dob_state->elapsed >= delay ? 0 : 1);
    }
    else
    {
        dob_state->elapsed = 0;
        write_io_value(write_io, arg, &io[OUT_IDX], 1);
    }
    dob_state->trig = input;
}

static bool
init(ddc_block_header_t * block, void * state, ddc_read_io_fn init_io)
{
    (void)block;
    (void)init_io;
    dob_state_t * dob_state = (dob_state_t *)state;
    dob_state->elapsed = 0;
    dob_state->trig = 1;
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
    .type_id = DDC_TYPE_DOB,
    .name = "dob",
    .num_io = NUM_IO,
    .state_size = sizeof(dob_state_t),
    .handler = handler,
    .init = init,
    .populate = populate,
};

ddc_block_type_t const *
ddc_block_type_dob(void)
{
    return &type;
}

ddc_error_t
ddc_register_dob(void)
{
    return ddc_register_block_type(&type);
}
