#include "block_common.h"
#include "ddc/builder.h"
#include "ddc/builtin_types.h"

#define MAX_STRING_LEN 40

enum
{
    IN_IDX,
    BASE_IDX,
    OUT_IDX,
    NUM_IO
};

static char *
strrev(char * str)
{
    char *p1, *p2;
    if (!str || !*str)
        return str;
    size_t len = 0;
    while (str[len])
        len++;
    for (p1 = str, p2 = str + len - 1; p1 < p2; ++p1, --p2)
    {
        *p1 ^= *p2;
        *p2 ^= *p1;
        *p1 ^= *p2;
    }
    return str;
}

static int
itoa_fn(int input_num, char * output_str, int output_len, int base)
{
    int i = 0;
    unsigned int sum;
    char * str = output_str;
    int len = output_len;
    if (!str || len == 0)
        return -1;
    if (base == 10 && input_num < 0)
    {
        str[0] = '-';
        str++;
        len--;
        sum = (unsigned int)(-input_num);
    }
    else
    {
        sum = (unsigned int)input_num;
    }
    do
    {
        int digit = sum % base;
        str[i++] = (digit < 10) ? ('0' + digit) : ('A' + digit - 10);
        sum /= base;
    } while (sum && i < (len - 1));
    if (i == (len - 1) && sum)
        return -1;
    str[i] = '\0';
    strrev(str);
    return 0;
}

static void
handler(ddc_block_header_t const * block, void * state, ddc_read_io_fn read_io, ddc_write_io_fn write_io, void * arg)
{
    (void)state;
    ddc_io_t const * io = block_io(block);
    int32_t input = read_io_value(read_io, arg, &io[IN_IDX]);
    int32_t base = read_io_value(read_io, arg, &io[BASE_IDX]);
    ddc_io_t const * io_end = io + NUM_IO;
    char * str = (char *)io_end;

    if (base <= 1 || base > 16)
        base = 10;
    if (itoa_fn(input, str, MAX_STRING_LEN, (int)base) < 0)
        str[0] = '\0';

    write_io_value(write_io, arg, &io[OUT_IDX], (int32_t)(intptr_t)str);
}

static bool
populate(ddc_object_ctx_t * ctx, void * user_data)
{
    (void)user_data;
    ddc_add_io(ctx, 2, 0, DDC_IO_FLAG_NONE);
    ddc_add_io(ctx, 2, 0, DDC_IO_FLAG_NONE);
    ddc_add_io(ctx, 5, 0, DDC_IO_FLAG_NONE);
    char * str = (char *)ddc_add_config(ctx, MAX_STRING_LEN);
    if (str)
        str[0] = '\0';
    return true;
}

static ddc_block_type_t const TYPE = {
    .type_id = DDC_TYPE_ITOA,
    .name = "itoa",
    .num_io = NUM_IO,
    .state_size = 0,
    .handler = handler,
    .init = NULL,
    .populate = populate,
};

ddc_error_t
ddc_register_itoa(void)
{
    return ddc_register_block_type(&TYPE);
}
