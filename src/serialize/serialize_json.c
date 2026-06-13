#include "ddc/builder.h"
#include "ddc/builtin_types.h"
#include "context_private.h"
#include "ddc/registry.h"
#include "ddc/serialize.h"
#include "ddc/types.h"

#include <json-c/json.h>

#include <stdlib.h>
#include <string.h>

/* ── flag helpers ── */

static char const *
flag_to_name(ddc_io_flags_t flags)
{
    switch (flags)
    {
    case DDC_IO_FLAG_NOT:
        return "not";
    case DDC_IO_FLAG_NEGATE:
        return "negate";
    default:
        return "none";
    }
}

static ddc_io_flags_t
flag_from_name(char const * name)
{
    if (strcmp(name, "not") == 0)
        return DDC_IO_FLAG_NOT;
    if (strcmp(name, "negate") == 0)
        return DDC_IO_FLAG_NEGATE;
    return DDC_IO_FLAG_NONE;
}

/* ── io_ref JSON helpers ── */

static struct json_object *
io_ref_to_json(ddc_io_t const * io)
{
    ddc_io_type_t const * t = ddc_find_io_type(io->io_id);
    struct json_object * obj = json_object_new_object();
    json_object_object_add(obj, "type", json_object_new_string(t ? t->name : "?"));
    json_object_object_add(obj, "instance", json_object_new_int64(io->instance));
    if (io->flags != DDC_IO_FLAG_NONE)
        json_object_object_add(obj, "flags", json_object_new_string(flag_to_name(io->flags)));
    return obj;
}

static bool
io_ref_from_json(struct json_object * obj, ddc_io_t * out)
{
    struct json_object * type_obj, * inst_obj, * flags_obj;

    if (!json_object_object_get_ex(obj, "type", &type_obj)
        || !json_object_object_get_ex(obj, "instance", &inst_obj))
        return false;

    char const * type_name = json_object_get_string(type_obj);
    ddc_io_type_t const * t = ddc_find_io_type_by_name(type_name);
    if (!t)
        return false;

    out->io_id = t->io_id;
    out->instance = (ddc_instance_t)json_object_get_int64(inst_obj);
    out->flags = DDC_IO_FLAG_NONE;
    memset(out->_pad, 0, sizeof(out->_pad));

    if (json_object_object_get_ex(obj, "flags", &flags_obj))
        out->flags = flag_from_name(json_object_get_string(flags_obj));

    return true;
}

/* ── config size helpers ── */

static size_t
config_json_size_bytes(ddc_type_id_t type_id, struct json_object * config_obj)
{
    if (type_id == DDC_TYPE_CALL)
    {
        struct json_object * params_obj;
        int num_params = 0;
        if (json_object_object_get_ex(config_obj, "params", &params_obj))
            num_params = json_object_array_length(params_obj);
        return sizeof(ddc_call_config_t) + (size_t)num_params * sizeof(ddc_io_t);
    }
    if (type_id == DDC_TYPE_SUBROUTINE)
        return sizeof(uint32_t);
    if (type_id == DDC_TYPE_STRING || type_id == DDC_TYPE_ITOA)
        return 40;
    return 0;
}

static bool
write_config_json_to_binary(ddc_type_id_t type_id, struct json_object * config_obj, uint8_t * buf, size_t buf_size)
{
    (void)buf_size;

    if (type_id == DDC_TYPE_CALL)
    {
        struct json_object * sub_id_obj, * params_obj;
        if (!json_object_object_get_ex(config_obj, "sub_id", &sub_id_obj))
            return false;

        ddc_call_config_t * cfg = (ddc_call_config_t *)buf;
        cfg->sub_id = (uint32_t)json_object_get_int64(sub_id_obj);
        cfg->num_params = 0;

        if (json_object_object_get_ex(config_obj, "params", &params_obj))
        {
            int n = json_object_array_length(params_obj);
            cfg->num_params = (uint8_t)n;
            if ((size_t)n > DDC_MAX_IO_PARAMS)
                n = DDC_MAX_IO_PARAMS;
            for (int i = 0; i < n; i++)
            {
                struct json_object * param = json_object_array_get_idx(params_obj, i);
                if (!io_ref_from_json(param, &cfg->params[i]))
                    return false;
            }
        }
        return true;
    }

    if (type_id == DDC_TYPE_SUBROUTINE)
    {
        struct json_object * sub_id_obj;
        if (!json_object_object_get_ex(config_obj, "sub_id", &sub_id_obj))
            return false;
        *(uint32_t *)buf = (uint32_t)json_object_get_int64(sub_id_obj);
        return true;
    }

    if (type_id == DDC_TYPE_STRING || type_id == DDC_TYPE_ITOA)
    {
        struct json_object * value_obj;
        if (!json_object_object_get_ex(config_obj, "value", &value_obj))
            return false;
        char const * str = json_object_get_string(value_obj);
        size_t len = strlen(str);
        if (len > 40)
            len = 40;
        memcpy(buf, str, len);
        memset(buf + len, 0, 40 - len);
        return true;
    }

    return false;
}

/* ── block JSON helpers ── */

static struct json_object *
block_to_json(uint8_t const * pos)
{
    ddc_block_header_t const * hdr = (ddc_block_header_t const *)pos;
    ddc_block_type_t const * type = ddc_find_block_type(hdr->type_id);
    uint8_t num_io = type ? type->num_io : 0;
    size_t io_size = (size_t)num_io * sizeof(ddc_io_t);
    size_t config_size = hdr->length - sizeof(*hdr) - io_size;
    ddc_io_t const * io = (ddc_io_t const *)(hdr + 1);
    uint8_t const * config_data = (uint8_t const *)(hdr + 1) + io_size;

    struct json_object * block = json_object_new_object();

    json_object_object_add(block, "type", json_object_new_string(type ? type->name : "?"));
    json_object_object_add(block, "sequence", json_object_new_int64(hdr->sequence));

    struct json_object * io_array = json_object_new_array();
    for (uint8_t i = 0; i < num_io; i++)
    {
        struct json_object * ref = io_ref_to_json(&io[i]);
        json_object_array_add(io_array, ref);
    }
    json_object_object_add(block, "io", io_array);

    if (config_size > 0)
    {
        if (type && type->type_id == DDC_TYPE_CALL)
        {
            ddc_call_config_t const * cfg = (ddc_call_config_t const *)config_data;
            struct json_object * cfg_obj = json_object_new_object();
            json_object_object_add(cfg_obj, "sub_id", json_object_new_int64(cfg->sub_id));
            if (cfg->num_params > 0)
            {
                struct json_object * params = json_object_new_array();
                uint8_t n = cfg->num_params;
                if (n > DDC_MAX_IO_PARAMS)
                    n = DDC_MAX_IO_PARAMS;
                for (uint8_t i = 0; i < n; i++)
                {
                    struct json_object * p = io_ref_to_json(&cfg->params[i]);
                    json_object_array_add(params, p);
                }
                json_object_object_add(cfg_obj, "params", params);
            }
            json_object_object_add(block, "config", cfg_obj);
        }
        else if (type && type->type_id == DDC_TYPE_SUBROUTINE)
        {
            uint32_t sub_id;
            memcpy(&sub_id, config_data, sizeof(sub_id));
            struct json_object * cfg_obj = json_object_new_object();
            json_object_object_add(cfg_obj, "sub_id", json_object_new_int64(sub_id));
            json_object_object_add(block, "config", cfg_obj);
        }
        else if (type && (type->type_id == DDC_TYPE_STRING || type->type_id == DDC_TYPE_ITOA))
        {
            size_t copy_len = config_size < 40 ? config_size : 40;
            char str[41];
            memcpy(str, config_data, copy_len);
            str[copy_len] = '\0';
            struct json_object * cfg_obj = json_object_new_object();
            json_object_object_add(cfg_obj, "value", json_object_new_string(str));
            json_object_object_add(block, "config", cfg_obj);
        }
        else
        {
            static char const hex[] = "0123456789abcdef";
            size_t hex_len = config_size * 2;
            char * hex_str = malloc(hex_len + 1);
            if (hex_str)
            {
                for (size_t i = 0; i < config_size; i++)
                {
                    hex_str[i * 2] = hex[(config_data[i] >> 4) & 0xf];
                    hex_str[i * 2 + 1] = hex[config_data[i] & 0xf];
                }
                hex_str[hex_len] = '\0';
                json_object_object_add(block, "config", json_object_new_string(hex_str));
                free(hex_str);
            }
        }
    }
    else
    {
        json_object_object_add(block, "config", NULL);
    }

    return block;
}

static bool
hex_to_binary(char const * hex, uint8_t * out, size_t out_len)
{
    size_t hex_len = strlen(hex);
    if (hex_len / 2 != out_len)
        return false;
    for (size_t i = 0; i < out_len; i++)
    {
        char byte[3] = {hex[i * 2], hex[i * 2 + 1], 0};
        char * end = NULL;
        long v = strtol(byte, &end, 16);
        if (*end != '\0')
            return false;
        out[i] = (uint8_t)v;
    }
    return true;
}

/* ── block populate callback for builder (used during load) ── */

typedef struct
{
    struct json_object * block;
    ddc_type_id_t type_id;
} load_block_ctx_t;

static bool
json_populate(ddc_object_ctx_t * ctx, void * user_data)
{
    load_block_ctx_t * lc = (load_block_ctx_t *)user_data;
    struct json_object * block = lc->block;
    ddc_type_id_t type_id = lc->type_id;

    struct json_object * io_array;
    if (json_object_object_get_ex(block, "io", &io_array))
    {
        int len = json_object_array_length(io_array);
        for (int i = 0; i < len; i++)
        {
            struct json_object * ref = json_object_array_get_idx(io_array, i);
            ddc_io_t io;
            if (!io_ref_from_json(ref, &io))
                return false;
            if (ddc_add_io(ctx, io.io_id, io.instance, io.flags) != DDC_ERROR_NONE)
                return false;
        }
    }

    struct json_object * config_obj;
    if (json_object_object_get_ex(block, "config", &config_obj)
        && !json_object_is_type(config_obj, json_type_null))
    {
        if (json_object_is_type(config_obj, json_type_object))
        {
            size_t cfg_size = config_json_size_bytes(type_id, config_obj);
            if (cfg_size > 0)
            {
                void * buf = ddc_add_config(ctx, cfg_size);
                if (!buf)
                    return false;
                if (!write_config_json_to_binary(type_id, config_obj, buf, cfg_size))
                    return false;
            }
        }
        else if (json_object_is_type(config_obj, json_type_string))
        {
            char const * hex = json_object_get_string(config_obj);
            size_t hex_len = strlen(hex);
            size_t bin_len = hex_len / 2;
            void * buf = ddc_add_config(ctx, bin_len);
            if (!buf)
                return false;
            if (!hex_to_binary(hex, buf, bin_len))
                return false;
        }
    }

    return true;
}

/* ── build subroutine body binary from JSON blocks array ── */

static uint8_t *
build_sub_body_from_json(struct json_object * blocks_array, size_t * out_size)
{
    int block_count = json_object_array_length(blocks_array);

    size_t total = 0;
    for (int i = 0; i < block_count; i++)
    {
        struct json_object * block = json_object_array_get_idx(blocks_array, i);
        struct json_object * type_obj, * io_array, * config_obj;

        json_object_object_get_ex(block, "type", &type_obj);
        char const * type_name = json_object_get_string(type_obj);
        ddc_block_type_t const * bt = ddc_find_block_type_by_name(type_name);
        if (!bt)
        {
            *out_size = 0;
            return NULL;
        }

        int io_count = 0;
        if (json_object_object_get_ex(block, "io", &io_array))
            io_count = json_object_array_length(io_array);

        size_t config_size = 0;
        if (json_object_object_get_ex(block, "config", &config_obj)
            && !json_object_is_type(config_obj, json_type_null))
        {
            if (json_object_is_type(config_obj, json_type_object))
                config_size = config_json_size_bytes(bt->type_id, config_obj);
            else if (json_object_is_type(config_obj, json_type_string))
            {
                char const * hex = json_object_get_string(config_obj);
                config_size = strlen(hex) / 2;
            }
        }

        total += sizeof(ddc_block_header_t) + (size_t)io_count * sizeof(ddc_io_t) + config_size;
    }

    uint8_t * buf = malloc(total);
    if (!buf)
    {
        *out_size = 0;
        return NULL;
    }

    uint8_t * pos = buf;
    for (int i = 0; i < block_count; i++)
    {
        struct json_object * block = json_object_array_get_idx(blocks_array, i);
        struct json_object * type_obj, * io_array, * config_obj;

        json_object_object_get_ex(block, "type", &type_obj);
        char const * type_name = json_object_get_string(type_obj);
        ddc_block_type_t const * bt = ddc_find_block_type_by_name(type_name);

        struct json_object * seq_obj;
        uint32_t sequence = 0;
        if (json_object_object_get_ex(block, "sequence", &seq_obj))
            sequence = (uint32_t)json_object_get_int64(seq_obj);

        int io_count = 0;
        if (json_object_object_get_ex(block, "io", &io_array))
            io_count = json_object_array_length(io_array);

        size_t config_size = 0;
        if (json_object_object_get_ex(block, "config", &config_obj)
            && !json_object_is_type(config_obj, json_type_null))
        {
            if (json_object_is_type(config_obj, json_type_object))
                config_size = config_json_size_bytes(bt->type_id, config_obj);
            else if (json_object_is_type(config_obj, json_type_string))
            {
                char const * hex = json_object_get_string(config_obj);
                config_size = strlen(hex) / 2;
            }
        }

        size_t block_len = sizeof(ddc_block_header_t) + (size_t)io_count * sizeof(ddc_io_t) + config_size;
        ddc_block_header_t * hdr = (ddc_block_header_t *)pos;
        hdr->sequence = sequence;
        hdr->length = (uint32_t)block_len;
        hdr->type_id = bt->type_id;
        pos += sizeof(*hdr);

        if (io_count > 0)
        {
            ddc_io_t * io_dst = (ddc_io_t *)pos;
            for (int j = 0; j < io_count; j++)
            {
                struct json_object * ref = json_object_array_get_idx(io_array, j);
                if (!io_ref_from_json(ref, &io_dst[j]))
                {
                    free(buf);
                    *out_size = 0;
                    return NULL;
                }
            }
            pos += (size_t)io_count * sizeof(ddc_io_t);
        }

        if (config_size > 0)
        {
            if (json_object_is_type(config_obj, json_type_object))
            {
                if (!write_config_json_to_binary(bt->type_id, config_obj, pos, config_size))
                {
                    free(buf);
                    *out_size = 0;
                    return NULL;
                }
            }
            else if (json_object_is_type(config_obj, json_type_string))
            {
                char const * hex = json_object_get_string(config_obj);
                if (!hex_to_binary(hex, pos, config_size))
                {
                    free(buf);
                    *out_size = 0;
                    return NULL;
                }
            }
            pos += config_size;
        }
    }

    *out_size = total;
    return buf;
}

/* ── save: binary → JSON ── */

static bool
json_save(char const * filename, void const * program, size_t size)
{
    uint8_t const * pos = (uint8_t const *)program;
    uint8_t const * end = pos + size;

    struct json_object * root = json_object_new_object();
    struct json_object * prog_obj = json_object_new_object();
    struct json_object * blocks = json_object_new_array();

    json_object_object_add(root, "program", prog_obj);
    json_object_object_add(prog_obj, "blocks", blocks);

    /* Phase 1: main blocks (up to and including END) */
    while (pos + sizeof(ddc_block_header_t) <= end)
    {
        ddc_block_header_t const * hdr = (ddc_block_header_t const *)pos;
        if (pos + hdr->length > end)
            break;

        struct json_object * block = block_to_json(pos);
        json_object_array_add(blocks, block);
        pos += hdr->length;

        if (hdr->type_id == DDC_END_TYPE_ID)
            break;
    }

    /* Phase 2: subroutines (after END) */
    struct json_object * subs_array = NULL;

    while (pos + sizeof(ddc_block_header_t) <= end)
    {
        ddc_block_header_t const * hdr = (ddc_block_header_t const *)pos;
        if (hdr->type_id != DDC_TYPE_SUBROUTINE)
            break;
        if (pos + hdr->length > end)
            break;

        uint32_t sub_id;
        memcpy(&sub_id, hdr + 1, sizeof(sub_id));

        struct json_object * sub_obj = json_object_new_object();
        json_object_object_add(sub_obj, "id", json_object_new_int64(sub_id));

        struct json_object * sub_blocks = json_object_new_array();
        uint8_t const * body_pos = pos + hdr->length;

        while (body_pos + sizeof(ddc_block_header_t) <= end)
        {
            ddc_block_header_t const * bhdr = (ddc_block_header_t const *)body_pos;
            if (bhdr->type_id == DDC_TYPE_SUBROUTINE)
                break;
            if (body_pos + bhdr->length > end)
                break;

            struct json_object * block = block_to_json(body_pos);
            json_object_array_add(sub_blocks, block);
            body_pos += bhdr->length;
        }

        json_object_object_add(sub_obj, "blocks", sub_blocks);

        if (!subs_array)
            subs_array = json_object_new_array();
        json_object_array_add(subs_array, sub_obj);

        pos = body_pos;
    }

    if (subs_array)
        json_object_object_add(prog_obj, "subroutines", subs_array);

    int ok = json_object_to_file_ext(filename, root, JSON_C_TO_STRING_PRETTY);
    json_object_put(root);

    return ok == 0;
}

/* ── load: JSON → binary ── */

static bool
json_load(char const * filename, ddc_builder_t * builder)
{
    struct json_object * root = json_object_from_file(filename);
    if (!root)
        return false;

    struct json_object * prog_obj;
    if (!json_object_object_get_ex(root, "program", &prog_obj))
    {
        json_object_put(root);
        return false;
    }

    struct json_object * blocks_array;
    if (!json_object_object_get_ex(prog_obj, "blocks", &blocks_array))
    {
        json_object_put(root);
        return false;
    }

    bool found_end = false;
    int count = json_object_array_length(blocks_array);

    for (int i = 0; i < count; i++)
    {
        struct json_object * block = json_object_array_get_idx(blocks_array, i);

        struct json_object * type_obj, * seq_obj;
        if (!json_object_object_get_ex(block, "type", &type_obj))
        {
            json_object_put(root);
            return false;
        }

        char const * type_name = json_object_get_string(type_obj);
        ddc_block_type_t const * bt = ddc_find_block_type_by_name(type_name);
        if (!bt)
        {
            json_object_put(root);
            return false;
        }

        if (bt->type_id == DDC_END_TYPE_ID)
            found_end = true;

        uint32_t sequence = 0;
        if (json_object_object_get_ex(block, "sequence", &seq_obj))
            sequence = (uint32_t)json_object_get_int64(seq_obj);

        load_block_ctx_t lc;
        lc.block = block;
        lc.type_id = bt->type_id;

        if (ddc_builder_add_object(builder, bt->type_id, sequence, json_populate, &lc) != DDC_ERROR_NONE)
        {
            json_object_put(root);
            return false;
        }
    }

    if (!found_end)
    {
        if (ddc_builder_add_object(builder, DDC_END_TYPE_ID, 255, NULL, NULL) != DDC_ERROR_NONE)
        {
            json_object_put(root);
            return false;
        }
    }

    struct json_object * subs_array;
    if (json_object_object_get_ex(prog_obj, "subroutines", &subs_array))
    {
        int sub_count = json_object_array_length(subs_array);
        for (int i = 0; i < sub_count; i++)
        {
            struct json_object * sub = json_object_array_get_idx(subs_array, i);

            struct json_object * id_obj, * sub_blocks;
            if (!json_object_object_get_ex(sub, "id", &id_obj)
                || !json_object_object_get_ex(sub, "blocks", &sub_blocks))
            {
                json_object_put(root);
                return false;
            }

            uint32_t sub_id = (uint32_t)json_object_get_int64(id_obj);

            size_t body_size;
            uint8_t * body = build_sub_body_from_json(sub_blocks, &body_size);
            if (!body)
            {
                json_object_put(root);
                return false;
            }

            ddc_error_t err = ddc_builder_add_subroutine(builder, sub_id, body, body_size);
            free(body);
            if (err != DDC_ERROR_NONE)
            {
                json_object_put(root);
                return false;
            }
        }
    }

    json_object_put(root);
    return true;
}

/* ── public serializer accessor ── */

static ddc_serializer_t const JSON_SERIALIZER = {
    .name = "json",
    .file_ext = "json",
    .save = json_save,
    .load = json_load,
};

ddc_serializer_t const *
ddc_json_serializer(void)
{
    return &JSON_SERIALIZER;
}
