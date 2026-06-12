#include "block_common.h"
#include "ddc/builder.h"
#include "ddc/builtin_types.h"

enum
{
    X_IDX,
    Y_IDX,
    MULT_IDX,
    OUT_IDX,
    NUM_IO
};

#define BRAD_PI_SHIFT 14
#define BRAD_PI (1 << BRAD_PI_SHIFT)
#define BRAD_2PI (BRAD_PI << 1)

#define OCTANTIFY(_x, _y, _o)                                                                                          \
    do                                                                                                                 \
    {                                                                                                                  \
        int _t;                                                                                                        \
        _o = 0;                                                                                                        \
        if (_y < 0)                                                                                                    \
        {                                                                                                              \
            _x = -_x;                                                                                                  \
            _y = -_y;                                                                                                  \
            _o += 4;                                                                                                   \
        }                                                                                                              \
        if (_x <= 0)                                                                                                   \
        {                                                                                                              \
            _t = _x;                                                                                                   \
            _x = _y;                                                                                                   \
            _y = -_t;                                                                                                  \
            _o += 2;                                                                                                   \
        }                                                                                                              \
        if (_x <= _y)                                                                                                  \
        {                                                                                                              \
            _t = _y - _x;                                                                                              \
            _x = _x + _y;                                                                                              \
            _y = _t;                                                                                                   \
            _o += 1;                                                                                                   \
        }                                                                                                              \
    } while (0)

#define QDIV(num, den, bits) (((num) << (bits)) / (den))

static unsigned int
atan2_approx(int x, int y)
{
    if (y == 0)
        return x >= 0 ? 0 : BRAD_PI;
    int const fixShift = 15;
    int phi, t, t2, dphi;
    OCTANTIFY(x, y, phi);
    phi *= BRAD_PI >> 2;
    t = QDIV(y, x, fixShift);
    t2 = -t * t >> fixShift;
    dphi = 0x0470;
    dphi = 0x1029 + ((t2 * dphi) >> fixShift);
    dphi = 0x1F0B + ((t2 * dphi) >> fixShift);
    dphi = 0x364C + ((t2 * dphi) >> fixShift);
    dphi = 0xA2FC + ((t2 * dphi) >> fixShift);
    dphi = (dphi * t) >> fixShift;
    return phi + ((dphi + 4) >> 3);
}

static void
handler(ddc_block_header_t const * block, void * state, ddc_read_io_fn read_io, ddc_write_io_fn write_io, void * arg)
{
    (void)state;
    ddc_io_t const * io = block_io(block);
    int32_t x = read_io_value(read_io, arg, &io[X_IDX]);
    int32_t y = read_io_value(read_io, arg, &io[Y_IDX]);
    int32_t mult = read_io_value(read_io, arg, &io[MULT_IDX]);
    int32_t out;

    out = (int32_t)atan2_approx(x, y);
    if (mult <= 0)
        mult = 1;
    out = ((out * 360 * mult) + BRAD_PI) / BRAD_2PI;
    write_io_value(write_io, arg, &io[OUT_IDX], out);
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

static ddc_block_type_t const TYPE = {
    .type_id = DDC_TYPE_ATAN2,
    .name = "atan2",
    .num_io = NUM_IO,
    .state_size = 0,
    .handler = handler,
    .init = NULL,
    .populate = populate,
};

ddc_error_t
ddc_register_atan2(void)
{
    return ddc_register_block_type(&TYPE);
}
