#include "ddc/builtin_types.h"
#include "ddc/builder.h"
#include "ddc/context.h"
#include "block_common.h"

enum { CODE_IDX, NUM_IO };

static void handler(
    ddc_block_header_t const *block,
    void                     *state,
    ddc_read_io_fn            read_io,
    ddc_write_io_fn           write_io,
    void                     *arg)
{
    (void)state;
    (void)write_io;
    ddc_io_t const *io = block_io(block);
    int32_t code = read_io_value(read_io, arg, &io[CODE_IDX]);
    ddc_error_set((ddc_context_t *)arg, DDC_ERROR_EXIT_REQUESTED);
    (void)code;
}

static bool populate(
    ddc_object_ctx_t *ctx,
    void             *user_data)
{
    (void)user_data;
    ddc_add_io(ctx, 3, 0, DDC_IO_FLAG_NONE);
    return true;
}

static ddc_block_type_t const TYPE = {
    .type_id    = DDC_TYPE_EXIT,
    .name       = "exit",
    .num_io     = NUM_IO,
    .state_size = 0,
    .handler    = handler,
    .init       = NULL,
    .populate   = populate,
};

ddc_error_t ddc_register_exit(void)
{
    return ddc_register_block_type(&TYPE);
}
