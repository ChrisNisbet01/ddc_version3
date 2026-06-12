#include "ddc/serialize.h"

#include "ddc/builder.h"
#include "ddc/registry.h"
#include "ddc/types.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static bool
raw_save(char const * filename, void const * program, size_t size)
{
    FILE * f = fopen(filename, "wb");
    if (!f)
        return false;
    size_t written = fwrite(program, 1, size, f);
    int ok = fclose(f);
    return written == size && ok == 0;
}

typedef struct
{
    ddc_builder_t * builder;
    uint8_t const * pos;
    uint8_t const * end;
} load_ctx_t;

static bool
load_populate(ddc_object_ctx_t * ctx, void * user_data)
{
    load_ctx_t * lc = (load_ctx_t *)user_data;
    ddc_block_header_t const * hdr = (ddc_block_header_t const *)lc->pos;
    ddc_block_type_t const * type = ddc_find_block_type(hdr->type_id);
    if (!type)
        return false;

    ddc_io_t const * io = (ddc_io_t const *)(hdr + 1);
    for (uint8_t i = 0; i < type->num_io; i++)
    {
        if (ddc_add_io(ctx, io[i].io_id, io[i].instance, io[i].flags) != DDC_ERROR_NONE)
            return false;
    }

    size_t io_size = type->num_io * sizeof(ddc_io_t);
    size_t config_size = hdr->length - sizeof(*hdr) - io_size;
    if (config_size > 0)
    {
        void * config = ddc_add_config(ctx, config_size);
        if (!config)
            return false;
        memcpy(config, (uint8_t const *)(hdr + 1) + io_size, config_size);
    }
    return true;
}

static bool
raw_load(char const * filename, ddc_builder_t * builder)
{
    FILE * f = fopen(filename, "rb");
    if (!f)
        return false;

    fseek(f, 0, SEEK_END);
    long file_size = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (file_size <= 0)
    {
        fclose(f);
        return false;
    }

    uint8_t * buf = (uint8_t *)malloc((size_t)file_size);
    if (!buf)
    {
        fclose(f);
        return false;
    }

    size_t read = fread(buf, 1, (size_t)file_size, f);
    fclose(f);
    if (read != (size_t)file_size)
    {
        free(buf);
        return false;
    }

    load_ctx_t lc;
    lc.builder = builder;
    lc.pos = buf;
    lc.end = buf + read;

    bool ok = true;
    while (lc.pos < lc.end)
    {
        ddc_block_header_t const * hdr = (ddc_block_header_t const *)lc.pos;
        if (lc.pos + sizeof(*hdr) > lc.end)
        {
            ok = false;
            break;
        }
        if (lc.pos + hdr->length > lc.end)
        {
            ok = false;
            break;
        }

        if (hdr->type_id == DDC_END_TYPE_ID)
        {
            if (ddc_builder_add_object(builder, hdr->type_id, hdr->sequence, NULL, NULL) != DDC_ERROR_NONE)
            {
                ok = false;
            }
            break;
        }

        if (ddc_builder_add_object(builder, hdr->type_id, hdr->sequence, load_populate, &lc) != DDC_ERROR_NONE)
        {
            ok = false;
            break;
        }
        lc.pos += hdr->length;
    }

    free(buf);
    return ok;
}

static ddc_serializer_t const RAW_SERIALIZER = {
    .name = "raw",
    .file_ext = "fbp",
    .save = raw_save,
    .load = raw_load,
};

ddc_serializer_t const *
ddc_raw_serializer(void)
{
    return &RAW_SERIALIZER;
}
