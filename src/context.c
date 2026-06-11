#include "ddc/context.h"
#include "ddc/registry.h"
#include "ddc/allocator.h"
#include "ddc/types.h"
#include <string.h>

struct ddc_context
{
    ddc_allocator_t alloc;
    uint8_t const  *program_base;
    size_t          program_size;
    uint8_t        *state_base;
    size_t          state_size;
    ddc_error_t     error;
    int             exit_code;
};

ddc_context_t *ddc_context_create(ddc_allocator_t const *alloc)
{
    if (!alloc) alloc = &ddc_allocator_default;
    ddc_context_t *ctx = alloc->alloc(sizeof(*ctx), alloc->user);
    if (ctx) {
        memset(ctx, 0, sizeof(*ctx));
        ctx->alloc = *alloc;
    }
    return ctx;
}

void ddc_context_destroy(ddc_context_t *ctx)
{
    if (!ctx) return;
    if (ctx->state_base)
        ctx->alloc.free(ctx->state_base, ctx->alloc.user);
    ctx->alloc.free(ctx, ctx->alloc.user);
}

ddc_error_t ddc_init(
    ddc_context_t  *ctx,
    void    const  *program_buffer,
    size_t          program_size)
{
    ctx->program_base = (uint8_t const *)program_buffer;
    ctx->program_size = program_size;

    size_t total_state = 0;
    uint8_t const *pos = ctx->program_base;
    uint8_t const *end = pos + program_size;

    while (pos < end) {
        ddc_block_header_t const *hdr = (void *)pos;
        if (hdr->type_id == DDC_END_TYPE_ID) break;
        if (pos + sizeof(*hdr) > end || pos + hdr->length > end)
            return DDC_ERROR_PROGRAM_CORRUPT;

        ddc_block_type_t const *type = ddc_find_block_type(hdr->type_id);
        if (!type) return DDC_ERROR_TYPE_NOT_REGISTERED;
        total_state += type->state_size;
        pos += hdr->length;
    }

    if (total_state) {
        ctx->state_base = ctx->alloc.alloc(total_state, ctx->alloc.user);
        if (!ctx->state_base) return DDC_ERROR_MALLOC_FAIL;
        memset(ctx->state_base, 0, total_state);
    }
    ctx->state_size = total_state;
    ctx->error = DDC_ERROR_NONE;
    ctx->exit_code = 0;

    pos = ctx->program_base;
    uint8_t *state_pos = ctx->state_base;

    while (pos < end) {
        ddc_block_header_t *hdr = (ddc_block_header_t *)pos;
        if (hdr->type_id == DDC_END_TYPE_ID) break;
        ddc_block_type_t const *type = ddc_find_block_type(hdr->type_id);
        if (type->init) {
            if (!type->init(hdr, state_pos, NULL))
                return DDC_ERROR_GENERAL;
        }
        pos += hdr->length;
        state_pos += type->state_size;
    }

    return DDC_ERROR_NONE;
}

ddc_error_t ddc_init_static(
    ddc_context_t  *ctx,
    void    const  *program_buffer,
    size_t          program_size,
    void           *state_buffer,
    size_t          state_buffer_size)
{
    ctx->program_base = (uint8_t const *)program_buffer;
    ctx->program_size = program_size;

    size_t total_state = 0;
    uint8_t const *pos = ctx->program_base;
    uint8_t const *end = pos + program_size;

    while (pos < end) {
        ddc_block_header_t const *hdr = (void *)pos;
        if (hdr->type_id == DDC_END_TYPE_ID) break;
        ddc_block_type_t const *type = ddc_find_block_type(hdr->type_id);
        if (!type) return DDC_ERROR_TYPE_NOT_REGISTERED;
        total_state += type->state_size;
        pos += hdr->length;
    }

    if (total_state > state_buffer_size)
        return DDC_ERROR_BUFFER_TOO_SMALL;

    ctx->state_base = state_buffer;
    ctx->state_size = total_state;
    memset(ctx->state_base, 0, total_state);

    pos = ctx->program_base;
    uint8_t *state_pos = ctx->state_base;

    while (pos < end) {
        ddc_block_header_t *hdr = (ddc_block_header_t *)pos;
        if (hdr->type_id == DDC_END_TYPE_ID) break;
        ddc_block_type_t const *type = ddc_find_block_type(hdr->type_id);
        if (type->init) {
            if (!type->init(hdr, state_pos, NULL))
                return DDC_ERROR_GENERAL;
        }
        pos += hdr->length;
        state_pos += type->state_size;
    }

    return DDC_ERROR_NONE;
}

ddc_error_t ddc_error_get(ddc_context_t const *ctx)
{
    return ctx ? ctx->error : DDC_ERROR_GENERAL;
}

void ddc_error_set(ddc_context_t *ctx, ddc_error_t err)
{
    if (ctx) ctx->error = err;
}
