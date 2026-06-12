#include "block_common.h"
#include "ddc/builder.h"
#include "ddc/builtin_types.h"

enum
{
    IN_IDX,
    DELTA_IDX,
    INTERVAL_IDX,
    OUT_IDX,
    NUM_IO
};

static unsigned int
gcd(unsigned int u, unsigned int v)
{
    int shift;
    if (u == 0)
        return v;
    if (v == 0)
        return u;
    for (shift = 0; ((u | v) & 1) == 0; ++shift)
    {
        u >>= 1;
        v >>= 1;
    }
    while ((u & 1) == 0)
        u >>= 1;
    do
    {
        while ((v & 1) == 0)
            v >>= 1;
        if (u > v)
        {
            unsigned int t = v;
            v = u;
            u = t;
        }
        v = v - u;
    } while (v != 0);
    return u << shift;
}

typedef struct
{
    int32_t delta_to_use;
    int32_t interval_to_use;
    int32_t current_output;
    int32_t interval_counter;
    int32_t last_delta;
    int32_t last_interval;
} rate_limit_state_t;

static void
handler(ddc_block_header_t const * block, void * state, ddc_read_io_fn read_io, ddc_write_io_fn write_io, void * arg)
{
    (void)arg;
    ddc_io_t const * io = block_io(block);
    int32_t input = read_io_value(read_io, arg, &io[IN_IDX]);
    int32_t delta = read_io_value(read_io, arg, &io[DELTA_IDX]);
    int32_t interval = read_io_value(read_io, arg, &io[INTERVAL_IDX]);
    rate_limit_state_t * st = (rate_limit_state_t *)state;

    if (delta < 0)
        delta = -delta;
    if (interval < 0)
        interval = 0;

    if (delta != st->last_delta || interval != st->last_interval)
    {
        unsigned int divisor = gcd((unsigned int)delta, (unsigned int)interval);
        if (divisor > 0)
        {
            st->delta_to_use = delta / (int32_t)divisor;
            st->interval_to_use = interval / (int32_t)divisor;
        }
        else
        {
            st->delta_to_use = 0;
            st->interval_to_use = 0;
        }
        st->last_delta = delta;
        st->last_interval = interval;
    }

    if (block->type_id == DDC_TYPE_UP_RATE_LIMIT)
    {
        if (input <= st->current_output)
        {
            st->current_output = input;
            st->interval_counter = 0;
        }
        else
        {
            if (st->delta_to_use > 0 && st->interval_to_use > 0)
            {
                if (st->interval_counter++ >= st->interval_to_use)
                {
                    st->current_output += st->delta_to_use;
                    if (st->current_output > input)
                        st->current_output = input;
                    st->interval_counter = 0;
                }
            }
            else
            {
                st->interval_counter = 0;
            }
        }
    }
    else
    {
        if (input >= st->current_output)
        {
            st->current_output = input;
            st->interval_counter = 0;
        }
        else
        {
            if (st->delta_to_use > 0 && st->interval_to_use > 0)
            {
                if (st->interval_counter++ >= st->interval_to_use)
                {
                    st->current_output -= st->delta_to_use;
                    if (st->current_output < input)
                        st->current_output = input;
                    st->interval_counter = 0;
                }
            }
            else
            {
                st->interval_counter = 0;
            }
        }
    }

    write_io_value(write_io, arg, &io[OUT_IDX], st->current_output);
}

static bool
populate(ddc_object_ctx_t * ctx, void * user_data)
{
    (void)user_data;
    ddc_add_io(ctx, 2, 0, DDC_IO_FLAG_NONE);
    ddc_add_io(ctx, 2, 0, DDC_IO_FLAG_NONE);
    ddc_add_io(ctx, 2, 0, DDC_IO_FLAG_NONE);
    ddc_add_io(ctx, 5, 0, DDC_IO_FLAG_NONE);
    return true;
}

static ddc_block_type_t const UP_TYPE = {
    .type_id = DDC_TYPE_UP_RATE_LIMIT,
    .name = "up_rate_limit",
    .num_io = NUM_IO,
    .state_size = sizeof(rate_limit_state_t),
    .handler = handler,
    .init = NULL,
    .populate = populate,
};

static ddc_block_type_t const DOWN_TYPE = {
    .type_id = DDC_TYPE_DOWN_RATE_LIMIT,
    .name = "down_rate_limit",
    .num_io = NUM_IO,
    .state_size = sizeof(rate_limit_state_t),
    .handler = handler,
    .init = NULL,
    .populate = populate,
};

ddc_error_t
ddc_register_rate_limit(void)
{
    ddc_error_t err = ddc_register_block_type(&UP_TYPE);
    if (err)
        return err;
    return ddc_register_block_type(&DOWN_TYPE);
}
