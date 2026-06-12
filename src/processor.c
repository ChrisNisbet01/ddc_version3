#include "context_private.h"
#include "ddc/builtin_types.h"
#include "ddc/registry.h"
#include "ddc/types.h"

#include <string.h>

void
ddc_program_run(ddc_context_t * ctx, ddc_read_io_fn read_io, ddc_write_io_fn write_io, void * io_arg)
{
    if (!ctx || !ctx->program_base)
        return;

    uint8_t const * pos = ctx->program_base;
    uint8_t const * end = pos + ctx->program_size;
    uint8_t * state = ctx->state_base;

    while (pos < end)
    {
        ddc_block_header_t const * hdr = (void *)pos;
        if (hdr->type_id == DDC_END_TYPE_ID)
        {
            if (ctx->frame_depth > 0)
            {
                struct ddc_call_frame * frame = &ctx->frame_stack[ctx->frame_depth - 1];
                ctx->frame_depth--;
                pos = frame->ret_prog;
                state = frame->ret_state;
                continue;
            }
            break;
        }
        if (ctx->exit_code)
            break;

        if (hdr->type_id == DDC_TYPE_RETURN)
        {
            if (ctx->frame_depth == 0)
            {
                ctx->error = DDC_ERROR_RETURN_WITHOUT_CALL;
                break;
            }
            ctx->frame_depth--;
            struct ddc_call_frame * frame = &ctx->frame_stack[ctx->frame_depth];
            pos = frame->ret_prog;
            state = frame->ret_state;
            continue;
        }

        if (hdr->type_id == DDC_TYPE_SUBROUTINE)
        {
            pos += hdr->length;
            continue;
        }

        if (hdr->type_id == DDC_TYPE_CALL)
        {
            ddc_call_config_t const * cfg = (ddc_call_config_t const *)(hdr + 1);
            if (cfg->sub_id >= DDC_MAX_SUBROUTINES || !ctx->sub_bodies[cfg->sub_id].block_start)
            {
                ctx->error = DDC_ERROR_SUBROUTINE_NOT_FOUND;
                break;
            }
            if (ctx->frame_depth >= DDC_MAX_CALL_DEPTH)
            {
                ctx->error = DDC_ERROR_CALL_DEPTH_EXCEEDED;
                break;
            }

            struct ddc_call_frame * frame = &ctx->frame_stack[ctx->frame_depth];
            frame->ret_prog = pos + hdr->length;
            frame->ret_state = state;
            frame->body_end = ctx->sub_bodies[cfg->sub_id].body_end;
            frame->param_count = cfg->num_params;
            if (cfg->num_params > 0 && cfg->num_params <= DDC_MAX_IO_PARAMS)
                memcpy(frame->param_map, cfg->params, cfg->num_params * sizeof(ddc_io_t));

            ctx->frame_depth++;
            pos = ctx->sub_bodies[cfg->sub_id].block_start;
            state = ctx->state_stack + (ctx->frame_depth - 1) * ctx->max_sub_state;
            continue;
        }

        ddc_block_type_t const * type = ddc_find_block_type(hdr->type_id);
        if (!type || !type->handler)
        {
            ctx->error = DDC_ERROR_TYPE_NOT_REGISTERED;
            break;
        }

        type->handler(hdr, state, read_io, write_io, io_arg);

        pos += hdr->length;
        state += type->state_size;

        if (ctx->frame_depth > 0)
        {
            struct ddc_call_frame * frame = &ctx->frame_stack[ctx->frame_depth - 1];
            if (pos >= frame->body_end)
            {
                ctx->frame_depth--;
                pos = frame->ret_prog;
                state = frame->ret_state;
            }
        }
    }
}
