#include "ddc/builtin_types.h"
#include "ddc/registry.h"
#include "block_common.h"

static void handler(
    ddc_block_header_t const *block,
    void                     *state,
    ddc_read_io_fn            read_io,
    ddc_write_io_fn           write_io,
    void                     *arg)
{
    (void)block;
    (void)state;
    (void)read_io;
    (void)write_io;
    (void)arg;
}

static bool init(
    ddc_block_header_t *block,
    void               *state,
    ddc_read_io_fn      init_io)
{
    (void)block;
    (void)state;
    (void)init_io;
    return true;
}

static bool populate(
    ddc_object_ctx_t *ctx,
    void             *user_data)
{
    (void)ctx;
    (void)user_data;

    uint32_t *sub_id = ddc_add_config(ctx, sizeof(uint32_t));
    if (!sub_id) return false;
    *sub_id = 0;
    return true;
}

static ddc_block_type_t const TYPE = {
    .type_id    = DDC_TYPE_SUBROUTINE,
    .name       = "subroutine",
    .num_io     = 0,
    .state_size = 0,
    .handler    = handler,
    .init       = init,
    .populate   = populate,
};

ddc_block_type_t const *ddc_block_type_subroutine(void) { return &TYPE; }
ddc_error_t ddc_register_subroutine(void) { return ddc_register_block_type(&TYPE); }
