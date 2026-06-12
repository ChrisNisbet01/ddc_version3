#include "block_common.h"
#include "ddc/builder.h"
#include "ddc/builtin_types.h"

enum
{
    LAT1_IDX,
    LON1_IDX,
    ALT1_IDX,
    LAT2_IDX,
    LON2_IDX,
    ALT2_IDX,
    BEARING_IDX,
    ZANGLE_IDX,
    XYDIST_IDX,
    XYZDIST_IDX,
    NUM_IO
};

#define CM_PER_METRE 100
#define METRES_PER_MINUTE_OF_ANGLE 1852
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

struct int_sqrt
{
    unsigned int sqrt;
    unsigned int frac;
};

static void
usqrt(unsigned long x, struct int_sqrt * q)
{
    unsigned long a = 0, r = 0, e;
    int i;
    for (i = 0; i < 17; i++)
    {
        r = (r << 2) + ((x >> 30) & 3);
        x <<= 2;
        a <<= 1;
        e = (a << 1) | 1;
        if (r >= e)
        {
            r -= e;
            a |= 1;
        }
    }
    q->frac = a & 1;
    q->sqrt = a >> 1;
}

static int
isin_S4(int x)
{
    int c, y;
    static int const qN = 13, qA = 12, B = 19900, C = 3516;
    c = x << (30 - qN);
    x -= 1 << qN;
    x = x << (31 - qN);
    x = x >> (31 - qN);
    x = x * x >> (2 * qN - 14);
    y = B - (x * C >> 14);
    y = (1 << qA) - (x * y >> 16);
    return c >= 0 ? y : -y;
}

static int
do_sine_approx(int angle, int divisor, int do_cosine)
{
    int result;
    if (divisor < 1)
        divisor = 1;
    angle = (angle * 91) / divisor;
    if (do_cosine)
        angle += 8192;
    result = isin_S4(angle);
    if (result < 0)
        result = ((result * 1000) - 2048) >> 12;
    else
        result = ((result * 1000) + 2048) >> 12;
    return result;
}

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
    int32_t lat1 = read_io_value(read_io, arg, &io[LAT1_IDX]);
    int32_t lon1 = read_io_value(read_io, arg, &io[LON1_IDX]);
    int32_t alt1 = read_io_value(read_io, arg, &io[ALT1_IDX]);
    int32_t lat2 = read_io_value(read_io, arg, &io[LAT2_IDX]);
    int32_t lon2 = read_io_value(read_io, arg, &io[LON2_IDX]);
    int32_t alt2 = read_io_value(read_io, arg, &io[ALT2_IDX]);

    int cos = do_sine_approx((lat1 + lat2) / 1200, 1000, 1);
    int delta_lon = (((lon2 - lon1) * cos) + 500) / 1000;
    int delta_lat = lat2 - lat1;
    int delta_alt = ((alt2 - alt1) + (CM_PER_METRE / 2)) / CM_PER_METRE;

    int bearing = (int)atan2_approx(delta_lat, delta_lon);
    bearing = ((bearing * 3600) + BRAD_PI) / BRAD_2PI;

    unsigned int x2y2 = (unsigned)(delta_lat * delta_lat) + (unsigned)(delta_lon * delta_lon);
    struct int_sqrt sq;
    usqrt(x2y2, &sq);
    int xy_dist = (int)sq.sqrt;
    if (sq.frac)
        xy_dist++;
    xy_dist = (xy_dist * METRES_PER_MINUTE_OF_ANGLE) / 10000;

    x2y2 = (unsigned)(xy_dist * xy_dist) + (unsigned)(delta_alt * delta_alt);
    usqrt(x2y2, &sq);
    int xyz_dist = (int)sq.sqrt;
    if (sq.frac)
        xyz_dist++;

    int z_angle = (int)atan2_approx(xy_dist, delta_alt);
    z_angle = ((z_angle * 3600) + BRAD_PI) / BRAD_2PI;

    write_io_value(write_io, arg, &io[BEARING_IDX], bearing);
    write_io_value(write_io, arg, &io[ZANGLE_IDX], z_angle);
    write_io_value(write_io, arg, &io[XYDIST_IDX], xy_dist);
    write_io_value(write_io, arg, &io[XYZDIST_IDX], xyz_dist);
}

static bool
populate(ddc_object_ctx_t * ctx, void * user_data)
{
    (void)user_data;
    ddc_add_io(ctx, 2, 0, DDC_IO_FLAG_NONE);
    ddc_add_io(ctx, 2, 0, DDC_IO_FLAG_NONE);
    ddc_add_io(ctx, 2, 0, DDC_IO_FLAG_NONE);
    ddc_add_io(ctx, 2, 0, DDC_IO_FLAG_NONE);
    ddc_add_io(ctx, 2, 0, DDC_IO_FLAG_NONE);
    ddc_add_io(ctx, 2, 0, DDC_IO_FLAG_NONE);
    ddc_add_io(ctx, 5, 0, DDC_IO_FLAG_NONE);
    ddc_add_io(ctx, 5, 0, DDC_IO_FLAG_NONE);
    ddc_add_io(ctx, 5, 0, DDC_IO_FLAG_NONE);
    ddc_add_io(ctx, 5, 0, DDC_IO_FLAG_NONE);
    return true;
}

static ddc_block_type_t const TYPE = {
    .type_id = DDC_TYPE_TRACKER,
    .name = "tracker",
    .num_io = NUM_IO,
    .state_size = 0,
    .handler = handler,
    .init = NULL,
    .populate = populate,
};

ddc_error_t
ddc_register_tracker(void)
{
    return ddc_register_block_type(&TYPE);
}
