#include "context_private.h"
#include "ddc/registry.h"
#include "ddc/types.h"

void ddc_program_run(
    ddc_context_t   *ctx,
    ddc_read_io_fn   read_io,
    ddc_write_io_fn  write_io,
    void            *io_arg)
{
    if (!ctx || !ctx->program_base) return;

    uint8_t const *pos  = ctx->program_base;
    uint8_t const *end  = pos + ctx->program_size;
    uint8_t       *state = ctx->state_base;

    while (pos < end) {
        ddc_block_header_t const *hdr = (void *)pos;
        if (hdr->type_id == DDC_END_TYPE_ID) break;
        if (ctx->exit_code) break;

        ddc_block_type_t const *type = ddc_find_block_type(hdr->type_id);
        if (!type || !type->handler) {
            ctx->error = DDC_ERROR_TYPE_NOT_REGISTERED;
            break;
        }

        type->handler(hdr, state, read_io, write_io, io_arg);

        pos   += hdr->length;
        state += type->state_size;
    }
}
