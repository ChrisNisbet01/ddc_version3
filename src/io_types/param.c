#include "context_private.h"
#include "ddc/registry.h"
#include "ddc/types.h"

static int32_t
param_read(void * io_ctx, ddc_instance_t instance)
{
    ddc_context_t * ctx = (ddc_context_t *)io_ctx;
    if (!ctx || ctx->frame_depth == 0)
        return 0;

    struct ddc_call_frame const * frame = &ctx->frame_stack[ctx->frame_depth - 1];
    if (instance >= frame->param_count)
        return 0;

    ddc_io_t const * caller_io = &frame->param_map[instance];
    ddc_io_type_t const * t = ddc_find_io_type(caller_io->io_id);
    if (!t)
        return 0;
    return t->read(t->io_ctx, caller_io->instance);
}

static void
param_write(void * io_ctx, ddc_instance_t instance, int32_t value)
{
    ddc_context_t * ctx = (ddc_context_t *)io_ctx;
    if (!ctx || ctx->frame_depth == 0)
        return;

    struct ddc_call_frame const * frame = &ctx->frame_stack[ctx->frame_depth - 1];
    if (instance >= frame->param_count)
        return;

    ddc_io_t const * caller_io = &frame->param_map[instance];
    ddc_io_type_t const * t = ddc_find_io_type(caller_io->io_id);
    if (!t)
        return;
    t->write(t->io_ctx, caller_io->instance, value);
}

ddc_io_type_t const *
ddc_param_io_type(void)
{
    static ddc_io_type_t const TYPE = {
        .io_id = DDC_IO_PARAM,
        .name = "param",
        .read = param_read,
        .write = param_write,
        .count = 0,
        .io_ctx = NULL,
    };
    return &TYPE;
}
