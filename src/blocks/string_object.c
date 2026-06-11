#include "ddc/builtin_types.h"
#include "ddc/builder.h"
#include "block_common.h"

#define MAX_STRING_LEN 40

enum { OUT_IDX, NUM_IO };

static void handler(
    ddc_block_header_t const *block,
    void                     *state,
    ddc_read_io_fn            read_io,
    ddc_write_io_fn           write_io,
    void                     *arg)
{
    (void)state;
    ddc_io_t const *io = block_io(block);
    ddc_io_t const *io_end = io + NUM_IO;
    char const *str = (char const *)io_end;
    write_io_value(write_io, arg, &io[OUT_IDX], (int32_t)(intptr_t)str);
}

static bool populate(
    ddc_object_ctx_t *ctx,
    void             *user_data)
{
    (void)user_data;
    ddc_add_io(ctx, 5, 0, DDC_IO_FLAG_NONE);
    char *str = (char *)ddc_add_config(ctx, MAX_STRING_LEN);
    if (str) {
        const char *src = user_data ? (const char *)user_data : "";
        for (int i = 0; i < MAX_STRING_LEN - 1 && src[i]; i++)
            str[i] = src[i];
        str[MAX_STRING_LEN - 1] = '\0';
    }
    return true;
}

static ddc_block_type_t const TYPE = {
    .type_id    = DDC_TYPE_STRING,
    .name       = "string",
    .num_io     = NUM_IO,
    .state_size = 0,
    .handler    = handler,
    .init       = NULL,
    .populate   = populate,
};

ddc_error_t ddc_register_string(void)
{
    return ddc_register_block_type(&TYPE);
}
