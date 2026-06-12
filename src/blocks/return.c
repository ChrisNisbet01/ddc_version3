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
    return true;
}

static ddc_block_type_t const TYPE = {
    .type_id    = DDC_TYPE_RETURN,
    .name       = "return",
    .num_io     = 0,
    .state_size = 0,
    .handler    = handler,
    .init       = init,
    .populate   = populate,
};

ddc_block_type_t const *ddc_block_type_return(void) { return &TYPE; }
ddc_error_t ddc_register_return(void) { return ddc_register_block_type(&TYPE); }
