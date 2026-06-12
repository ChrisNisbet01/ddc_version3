#include "ddc/builder.h"
#include "ddc/registry.h"
#include "ddc/allocator.h"
#include "ddc/types.h"
#include "ddc/builtin_types.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

typedef struct
{
    ddc_type_id_t  type_id;
    uint32_t       sequence;
    ddc_io_t      *io_list;
    uint8_t        num_io_set;
    uint8_t       *config_data;
    size_t         config_size;
} ddc_object_entry_t;

typedef struct
{
    uint32_t           sub_id;
    uint8_t const     *body;
    size_t             body_size;
} ddc_sub_entry_t;

struct ddc_builder
{
    ddc_allocator_t     alloc;
    ddc_object_entry_t *entries;
    size_t              count;
    size_t              capacity;
    ddc_object_entry_t *current;
    ddc_sub_entry_t    *subs;
    size_t              sub_count;
    size_t              sub_capacity;
};

struct ddc_object_ctx
{
    ddc_object_entry_t *entry;
    uint8_t             io_index;
};

ddc_builder_t *ddc_builder_create(ddc_allocator_t const *alloc)
{
    if (!alloc) alloc = &ddc_allocator_default;
    ddc_builder_t *b = alloc->alloc(sizeof(*b), alloc->user);
    if (!b) return NULL;
    memset(b, 0, sizeof(*b));
    b->alloc = *alloc;
    b->capacity = 64;
    b->entries = alloc->alloc(sizeof(ddc_object_entry_t) * b->capacity, alloc->user);
    if (!b->entries) { alloc->free(b, alloc->user); return NULL; }
    memset(b->entries, 0, sizeof(ddc_object_entry_t) * b->capacity);
    return b;
}

void ddc_builder_destroy(ddc_builder_t *builder)
{
    if (!builder) return;
    for (size_t i = 0; i < builder->count; i++) {
        ddc_object_entry_t *e = &builder->entries[i];
        if (e->io_list)     builder->alloc.free(e->io_list, builder->alloc.user);
        if (e->config_data) builder->alloc.free(e->config_data, builder->alloc.user);
    }
    builder->alloc.free(builder->entries, builder->alloc.user);
    if (builder->subs) {
        for (size_t i = 0; i < builder->sub_count; i++) {
            if (builder->subs[i].body)
                builder->alloc.free((void *)builder->subs[i].body, builder->alloc.user);
        }
        builder->alloc.free(builder->subs, builder->alloc.user);
    }
    builder->alloc.free(builder, builder->alloc.user);
}

ddc_error_t ddc_builder_add_object(
    ddc_builder_t   *builder,
    ddc_type_id_t    type_id,
    uint32_t         sequence,
    ddc_populate_fn  populate,
    void            *user_data)
{
    ddc_block_type_t const *type = ddc_find_block_type(type_id);
    if (!type) return DDC_ERROR_TYPE_NOT_REGISTERED;

    if (builder->count >= builder->capacity)
        return DDC_ERROR_TOO_MANY_BLOCKS;

    size_t idx = builder->count++;
    ddc_object_entry_t *e = &builder->entries[idx];
    memset(e, 0, sizeof(*e));
    e->type_id  = type_id;
    e->sequence = sequence;

    if (type->num_io > 0) {
        e->io_list = builder->alloc.alloc(
            sizeof(ddc_io_t) * type->num_io, builder->alloc.user);
        if (!e->io_list) return DDC_ERROR_MALLOC_FAIL;
        memset(e->io_list, 0, sizeof(ddc_io_t) * type->num_io);
    }

    if (populate) {
        ddc_object_ctx_t ctx;
        ctx.entry    = e;
        ctx.io_index = 0;
        builder->current = e;
        populate(&ctx, user_data);
        builder->current = NULL;

        if (type->num_io > 0 && ctx.io_index != type->num_io)
            return DDC_ERROR_BAD_IO_INDEX;
    }

    return DDC_ERROR_NONE;
}

ddc_error_t ddc_add_io(
    ddc_object_ctx_t *ctx,
    ddc_io_id_t       io_id,
    ddc_instance_t    instance,
    ddc_io_flags_t    flags)
{
    ddc_block_type_t const *type = ddc_find_block_type(ctx->entry->type_id);
    if (!type) return DDC_ERROR_TYPE_NOT_REGISTERED;
    if (ctx->io_index >= type->num_io) return DDC_ERROR_BAD_IO_INDEX;

    ddc_io_t *io = &ctx->entry->io_list[ctx->io_index++];
    io->io_id    = io_id;
    io->instance = instance;
    io->flags    = flags;
    return DDC_ERROR_NONE;
}

void *ddc_add_config(
    ddc_object_ctx_t *ctx,
    size_t            size)
{
    if (size == 0) return NULL;
    ctx->entry->config_data = malloc(size);
    if (!ctx->entry->config_data) return NULL;
    ctx->entry->config_size = size;
    return ctx->entry->config_data;
}

void *ddc_builder_build(
    ddc_builder_t *builder,
    size_t        *out_program_size,
    size_t        *out_state_size)
{
    size_t total_prog  = 0;
    size_t total_state = 0;

    for (size_t i = 0; i < builder->count; i++) {
        ddc_object_entry_t *e = &builder->entries[i];
        ddc_block_type_t const *t = ddc_find_block_type(e->type_id);
        size_t block_len = sizeof(ddc_block_header_t)
                         + t->num_io * sizeof(ddc_io_t)
                         + e->config_size;
        total_prog += block_len;
        total_state += t->state_size;
    }

    for (size_t i = 0; i < builder->sub_count; i++) {
        ddc_sub_entry_t *s = &builder->subs[i];
        size_t marker_len = sizeof(ddc_block_header_t) + sizeof(uint32_t);
        total_prog += marker_len + s->body_size;
    }

    uint8_t *prog = builder->alloc.alloc(total_prog, builder->alloc.user);
    if (!prog) return NULL;
    uint8_t *pos = prog;

    for (size_t i = 0; i < builder->count; i++) {
        ddc_object_entry_t *e = &builder->entries[i];
        ddc_block_type_t const *t = ddc_find_block_type(e->type_id);
        size_t block_len = sizeof(ddc_block_header_t)
                         + t->num_io * sizeof(ddc_io_t)
                         + e->config_size;

        ddc_block_header_t *hdr = (void *)pos;
        hdr->sequence = e->sequence;
        hdr->length   = (uint32_t)block_len;
        hdr->type_id  = e->type_id;
        pos += sizeof(*hdr);

        if (t->num_io > 0) {
            memcpy(pos, e->io_list, t->num_io * sizeof(ddc_io_t));
            pos += t->num_io * sizeof(ddc_io_t);
        }

        if (e->config_data && e->config_size > 0) {
            memcpy(pos, e->config_data, e->config_size);
            pos += e->config_size;
        }
    }

    for (size_t i = 0; i < builder->sub_count; i++) {
        ddc_sub_entry_t *s = &builder->subs[i];

        size_t marker_len = sizeof(ddc_block_header_t) + sizeof(uint32_t);
        ddc_block_header_t *hdr = (void *)pos;
        hdr->sequence = 0;
        hdr->length   = (uint32_t)marker_len;
        hdr->type_id  = DDC_TYPE_SUBROUTINE;
        pos += sizeof(*hdr);

        *(uint32_t *)pos = s->sub_id;
        pos += sizeof(uint32_t);

        if (s->body_size > 0) {
            memcpy(pos, s->body, s->body_size);
            pos += s->body_size;
        }
    }

    *out_program_size = total_prog;
    *out_state_size   = total_state;
    return prog;
}

void ddc_builder_print(ddc_builder_t const *builder)
{
    for (size_t i = 0; i < builder->count; i++) {
        ddc_object_entry_t const *e = &builder->entries[i];
        ddc_block_type_t const *t = ddc_find_block_type(e->type_id);
        printf("  [%u] %s (%u)\n", e->sequence,
               t ? t->name : "???",
               (unsigned)e->type_id);
        for (uint8_t j = 0; j < (t ? t->num_io : 0); j++) {
            ddc_io_t const *io = &e->io_list[j];
            ddc_io_type_t const *iot = ddc_find_io_type(io->io_id);
            printf("       io%u: %s[%u]\n", j,
                   iot ? iot->name : "???",
                   (unsigned)io->instance);
        }
    }
    for (size_t i = 0; i < builder->sub_count; i++) {
        ddc_sub_entry_t const *s = &builder->subs[i];
        printf("  sub[%u]: %zu bytes\n",
               (unsigned)s->sub_id, s->body_size);
    }
}

ddc_error_t ddc_builder_add_subroutine(
    ddc_builder_t  *builder,
    uint32_t        sub_id,
    void    const  *body_buffer,
    size_t          body_size)
{
    if (builder->sub_count >= builder->sub_capacity) {
        size_t new_cap = builder->sub_capacity ? builder->sub_capacity * 2 : 8;
        ddc_sub_entry_t *new_subs = builder->alloc.alloc(
            sizeof(ddc_sub_entry_t) * new_cap, builder->alloc.user);
        if (!new_subs) return DDC_ERROR_MALLOC_FAIL;
        if (builder->subs) {
            memcpy(new_subs, builder->subs,
                   sizeof(ddc_sub_entry_t) * builder->sub_count);
            builder->alloc.free(builder->subs, builder->alloc.user);
        }
        builder->subs = new_subs;
        builder->sub_capacity = new_cap;
    }

    ddc_sub_entry_t *s = &builder->subs[builder->sub_count++];
    s->sub_id = sub_id;
    s->body = NULL;
    s->body_size = 0;

    if (body_buffer && body_size > 0) {
        s->body = builder->alloc.alloc(body_size, builder->alloc.user);
        if (!s->body) return DDC_ERROR_MALLOC_FAIL;
        memcpy((void *)s->body, body_buffer, body_size);
        s->body_size = body_size;
    }

    return DDC_ERROR_NONE;
}

ddc_error_t ddc_builder_load_subroutine(
    ddc_builder_t  *builder,
    uint32_t        sub_id,
    char    const  *file_path)
{
    FILE *f = fopen(file_path, "rb");
    if (!f) return DDC_ERROR_FILE_OPEN_FAILED;

    if (fseek(f, 0, SEEK_END) != 0) { fclose(f); return DDC_ERROR_FILE_READ_ERROR; }
    long sz = ftell(f);
    if (sz < 0) { fclose(f); return DDC_ERROR_FILE_READ_ERROR; }
    rewind(f);

    uint8_t *buf = builder->alloc.alloc((size_t)sz, builder->alloc.user);
    if (!buf) { fclose(f); return DDC_ERROR_MALLOC_FAIL; }

    size_t n = fread(buf, 1, (size_t)sz, f);
    fclose(f);
    if ((long)n != sz) {
        builder->alloc.free(buf, builder->alloc.user);
        return DDC_ERROR_FILE_READ_ERROR;
    }

    ddc_error_t err = ddc_builder_add_subroutine(builder, sub_id, buf, (size_t)sz);
    builder->alloc.free(buf, builder->alloc.user);
    return err;
}
