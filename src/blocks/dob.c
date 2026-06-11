#include "ddc/builtin_types.h"
#include "ddc/registry.h"
#include "block_common.h"

enum { IN_IDX, DELAY_IDX, OUT_IDX, NUM_IO };

static void handler(ddc_block_header_t const *block, void *state,
                    ddc_read_io_fn read_io, ddc_write_io_fn write_io, void *arg)
{
    ddc_io_t const *io    = block_io(block);
    int32_t         input = read_io_value(read_io, arg, &io[IN_IDX]);
    int32_t         delay = read_io_value(read_io, arg, &io[DELAY_IDX]);
    int32_t        *elapsed = state_ptr(state, 0);
    int32_t        *trig    = state_ptr(state, sizeof(int32_t));

    if (!input) {
        if (*trig != 0) *elapsed = 0;
        (*elapsed)++;
        write_io_value(write_io, arg, &io[OUT_IDX], *elapsed >= delay ? 0 : 1);
    } else {
        *elapsed = 0;
        write_io_value(write_io, arg, &io[OUT_IDX], 1);
    }
    *trig = input;
}

static bool init(ddc_block_header_t *block, void *state, ddc_read_io_fn init_io)
{
    (void)block;
    (void)init_io;
    int32_t *elapsed = state_ptr(state, 0);
    int32_t *trig    = state_ptr(state, sizeof(int32_t));
    *elapsed = 0;
    *trig    = 1;
    return true;
}

static bool populate(ddc_object_ctx_t *ctx, void *user_data)
{
    (void)user_data;
    return ddc_add_io(ctx, 0, 0, DDC_IO_FLAG_NONE) == DDC_ERROR_NONE
        && ddc_add_io(ctx, 0, 0, DDC_IO_FLAG_NONE) == DDC_ERROR_NONE
        && ddc_add_io(ctx, 0, 0, DDC_IO_FLAG_NONE) == DDC_ERROR_NONE;
}

static ddc_block_type_t const type = {
    .type_id    = DDC_TYPE_DOB,
    .name       = "dob",
    .num_io     = NUM_IO,
    .state_size = sizeof(int32_t) * 2,
    .handler    = handler,
    .init       = init,
    .populate   = populate,
};

ddc_block_type_t const *ddc_block_type_dob(void) { return &type; }
