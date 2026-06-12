#include "context_private.h"
#include "ddc/allocator.h"
#include "ddc/builtin_types.h"
#include "ddc/registry.h"
#include "ddc/types.h"

#include <string.h>

ddc_context_t *
ddc_context_create(ddc_allocator_t const * alloc)
{
    if (!alloc)
        alloc = &ddc_allocator_default;
    ddc_context_t * ctx = alloc->alloc(sizeof(*ctx), alloc->user);
    if (ctx)
    {
        memset(ctx, 0, sizeof(*ctx));
        ctx->alloc = *alloc;
    }
    return ctx;
}

void
ddc_context_destroy(ddc_context_t * ctx)
{
    if (!ctx)
        return;
    if (ctx->state_base)
        ctx->alloc.free(ctx->state_base, ctx->alloc.user);
    if (ctx->state_stack)
        ctx->alloc.free(ctx->state_stack, ctx->alloc.user);
    ctx->alloc.free(ctx, ctx->alloc.user);
}

static ddc_error_t
scan_subroutines(ddc_context_t * ctx, uint8_t const * pos, uint8_t const * end)
{
    ctx->sub_count = 0;

    while (pos < end)
    {
        ddc_block_header_t const * shdr = (void *)pos;

        if (shdr->type_id != DDC_TYPE_SUBROUTINE)
            break;

        if (pos + sizeof(*shdr) > end || pos + shdr->length > end)
            return DDC_ERROR_PROGRAM_CORRUPT;

        if (ctx->sub_count >= DDC_MAX_SUBROUTINES)
            return DDC_ERROR_TOO_MANY_BLOCKS;

        uint32_t sub_id = *(uint32_t const *)(shdr + 1);
        if (sub_id >= DDC_MAX_SUBROUTINES)
            return DDC_ERROR_SUBROUTINE_NOT_FOUND;

        uint8_t const * body_start = pos + shdr->length;
        uint8_t const * body_pos = body_start;

        while (body_pos < end)
        {
            ddc_block_header_t const * bhdr = (void *)body_pos;
            if (bhdr->type_id == DDC_TYPE_SUBROUTINE)
                break;
            if (bhdr->type_id == DDC_END_TYPE_ID)
                return DDC_ERROR_PROGRAM_CORRUPT;
            if (body_pos + sizeof(*bhdr) > end || body_pos + bhdr->length > end)
                return DDC_ERROR_PROGRAM_CORRUPT;
            body_pos += bhdr->length;
        }

        ctx->sub_bodies[sub_id].block_start = body_start;
        ctx->sub_bodies[sub_id].body_end = body_pos;
        ctx->sub_count++;

        pos = body_pos;
    }

    return DDC_ERROR_NONE;
}

static ddc_error_t
compute_and_init_sub_state(ddc_context_t * ctx)
{
    size_t max_state = 0;

    for (size_t s = 0; s < DDC_MAX_SUBROUTINES; s++)
    {
        uint8_t const * pos = ctx->sub_bodies[s].block_start;
        uint8_t const * end = ctx->sub_bodies[s].body_end;
        if (!pos)
            continue;

        size_t total = 0;
        while (pos < end)
        {
            ddc_block_header_t const * hdr = (void *)pos;
            ddc_block_type_t const * t = ddc_find_block_type(hdr->type_id);
            if (!t)
                return DDC_ERROR_TYPE_NOT_REGISTERED;
            total += t->state_size;
            pos += hdr->length;
        }
        if (total > max_state)
            max_state = total;
    }

    ctx->max_sub_state = max_state;

    if (max_state == 0 || ctx->sub_count == 0)
        return DDC_ERROR_NONE;

    size_t stack_size = DDC_MAX_CALL_DEPTH * max_state;
    ctx->state_stack = ctx->alloc.alloc(stack_size, ctx->alloc.user);
    if (!ctx->state_stack)
        return DDC_ERROR_MALLOC_FAIL;
    memset(ctx->state_stack, 0, stack_size);
    ctx->state_stack_size = stack_size;

    for (size_t s = 0; s < DDC_MAX_SUBROUTINES; s++)
    {
        uint8_t const * pos = ctx->sub_bodies[s].block_start;
        uint8_t const * end = ctx->sub_bodies[s].body_end;
        if (!pos)
            continue;

        uint8_t * state_pos = ctx->state_stack;
        while (pos < end)
        {
            ddc_block_header_t * hdr = (ddc_block_header_t *)pos;
            ddc_block_type_t const * t = ddc_find_block_type(hdr->type_id);
            if (t->init)
            {
                if (!t->init(hdr, state_pos, NULL))
                    return DDC_ERROR_GENERAL;
            }
            pos += hdr->length;
            state_pos += t->state_size;
        }
    }

    return DDC_ERROR_NONE;
}

ddc_error_t
ddc_init(ddc_context_t * ctx, void const * program_buffer, size_t program_size)
{
    ctx->program_base = (uint8_t const *)program_buffer;
    ctx->program_size = program_size;

    size_t total_state = 0;
    uint8_t const * pos = ctx->program_base;
    uint8_t const * end = pos + program_size;

    while (pos < end)
    {
        ddc_block_header_t const * hdr = (void *)pos;
        if (hdr->type_id == DDC_END_TYPE_ID)
            break;
        if (pos + sizeof(*hdr) > end || pos + hdr->length > end)
            return DDC_ERROR_PROGRAM_CORRUPT;

        ddc_block_type_t const * type = ddc_find_block_type(hdr->type_id);
        if (!type)
            return DDC_ERROR_TYPE_NOT_REGISTERED;
        total_state += type->state_size;
        pos += hdr->length;
    }

    if (total_state)
    {
        ctx->state_base = ctx->alloc.alloc(total_state, ctx->alloc.user);
        if (!ctx->state_base)
            return DDC_ERROR_MALLOC_FAIL;
        memset(ctx->state_base, 0, total_state);
    }
    ctx->state_size = total_state;
    ctx->error = DDC_ERROR_NONE;
    ctx->exit_code = 0;

    pos = ctx->program_base;
    uint8_t * state_pos = ctx->state_base;

    while (pos < end)
    {
        ddc_block_header_t * hdr = (ddc_block_header_t *)pos;
        if (hdr->type_id == DDC_END_TYPE_ID)
        {
            pos += hdr->length;
            break;
        }
        ddc_block_type_t const * type = ddc_find_block_type(hdr->type_id);
        if (type->init)
        {
            if (!type->init(hdr, state_pos, NULL))
                return DDC_ERROR_GENERAL;
        }
        pos += hdr->length;
        state_pos += type->state_size;
    }

    ddc_error_t err = scan_subroutines(ctx, pos, end);
    if (err != DDC_ERROR_NONE)
        return err;

    return compute_and_init_sub_state(ctx);
}

ddc_error_t
ddc_init_static(
    ddc_context_t * ctx, void const * program_buffer, size_t program_size, void * state_buffer, size_t state_buffer_size
)
{
    ctx->program_base = (uint8_t const *)program_buffer;
    ctx->program_size = program_size;

    size_t total_state = 0;
    uint8_t const * pos = ctx->program_base;
    uint8_t const * end = pos + program_size;

    while (pos < end)
    {
        ddc_block_header_t const * hdr = (void *)pos;
        if (hdr->type_id == DDC_END_TYPE_ID)
            break;
        ddc_block_type_t const * type = ddc_find_block_type(hdr->type_id);
        if (!type)
            return DDC_ERROR_TYPE_NOT_REGISTERED;
        total_state += type->state_size;
        pos += hdr->length;
    }

    if (total_state > state_buffer_size)
        return DDC_ERROR_BUFFER_TOO_SMALL;

    ctx->state_base = state_buffer;
    ctx->state_size = total_state;
    memset(ctx->state_base, 0, total_state);

    pos = ctx->program_base;
    uint8_t * state_pos = ctx->state_base;

    while (pos < end)
    {
        ddc_block_header_t * hdr = (ddc_block_header_t *)pos;
        if (hdr->type_id == DDC_END_TYPE_ID)
        {
            pos += hdr->length;
            break;
        }
        ddc_block_type_t const * type = ddc_find_block_type(hdr->type_id);
        if (type->init)
        {
            if (!type->init(hdr, state_pos, NULL))
                return DDC_ERROR_GENERAL;
        }
        pos += hdr->length;
        state_pos += type->state_size;
    }

    return DDC_ERROR_NONE;
}

ddc_error_t
ddc_error_get(ddc_context_t const * ctx)
{
    return ctx ? ctx->error : DDC_ERROR_GENERAL;
}

void
ddc_error_set(ddc_context_t * ctx, ddc_error_t err)
{
    if (ctx)
        ctx->error = err;
}
