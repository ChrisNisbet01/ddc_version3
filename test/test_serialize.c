#include "context_private.h"
#include "ddc/builtin_types.h"
#include "ddc/ddc.h"
#include "ddc/serialize.h"
#include "test_harness.h"

#include <json-c/json.h>

/* Declared in serialize_raw.c */
extern ddc_serializer_t const * ddc_raw_serializer(void);

/* Declared in serialize_json.c */
extern ddc_serializer_t const * ddc_json_serializer(void);

static int32_t
dispatch_read_io(void * arg, ddc_io_t const * io)
{
    ddc_io_type_t const * t = ddc_find_io_type(io->io_id);
    if (!t)
        return 0;
    return t->read(t->io_ctx ? t->io_ctx : arg, io->instance);
}

static void
dispatch_write_io(void * arg, ddc_io_t const * io, int32_t value)
{
    ddc_io_type_t const * t = ddc_find_io_type(io->io_id);
    if (!t)
        return;
    t->write(t->io_ctx ? t->io_ctx : arg, io->instance, value);
}

static void
test_raw_serialize_save_load(void)
{
    TEST("raw serialize save and load");
    ddc_register_builtin_io_types();
    ddc_register_builtin_block_types();

    ddc_builder_t * b = ddc_builder_create(NULL);
    ASSERT(b != NULL, "builder create");

    ddc_error_t err = ddc_builder_add_object(b, DDC_TYPE_ADD, 1, NULL, NULL);
    ASSERT(err == DDC_ERROR_NONE, "add add object");

    err = ddc_builder_add_object(b, DDC_TYPE_END, 255, NULL, NULL);
    ASSERT(err == DDC_ERROR_NONE, "add end object");

    size_t prog_size, state_size;
    void * prog = ddc_builder_build(b, &prog_size, &state_size);
    ASSERT(prog != NULL, "build");

    ddc_serializer_t const * ser = ddc_raw_serializer();
    ASSERT(ser != NULL, "get raw serializer");
    ASSERT(ser->save != NULL, "save fn");
    ASSERT(ser->load != NULL, "load fn");

    bool ok = ser->save("/tmp/ddc_test_raw.fbp", prog, prog_size);
    ASSERT(ok, "save to file");

    ddc_builder_t * b2 = ddc_builder_create(NULL);
    ASSERT(b2 != NULL, "builder2 create");

    ok = ser->load("/tmp/ddc_test_raw.fbp", b2);
    ASSERT(ok, "load from file");

    size_t prog2_size, state2_size;
    void * prog2 = ddc_builder_build(b2, &prog2_size, &state2_size);
    ASSERT(prog2 != NULL, "build2");
    ASSERT(prog_size == prog2_size, "same program size");
    ASSERT(memcmp(prog, prog2, prog_size) == 0, "identical program data");

    free(prog2);
    ddc_builder_destroy(b2);
    free(prog);
    ddc_builder_destroy(b);
    PASS;
}

static void
test_raw_serialize_empty(void)
{
    TEST("raw serialize empty end-only program");
    ddc_register_builtin_block_types();

    ddc_builder_t * b = ddc_builder_create(NULL);
    ASSERT(b != NULL, "builder create");

    ddc_error_t err = ddc_builder_add_object(b, DDC_TYPE_END, 255, NULL, NULL);
    ASSERT(err == DDC_ERROR_NONE, "add end");

    size_t prog_size, state_size;
    void * prog = ddc_builder_build(b, &prog_size, &state_size);
    ASSERT(prog != NULL, "build");

    ddc_serializer_t const * ser = ddc_raw_serializer();
    bool ok = ser->save("/tmp/ddc_test_empty.fbp", prog, prog_size);
    ASSERT(ok, "save");

    ddc_builder_t * b2 = ddc_builder_create(NULL);
    ok = ser->load("/tmp/ddc_test_empty.fbp", b2);
    ASSERT(ok, "load");

    size_t p2s, s2s;
    void * prog2 = ddc_builder_build(b2, &p2s, &s2s);
    ASSERT(prog2 != NULL, "build2");
    ASSERT(prog_size == p2s, "same size");
    ASSERT(memcmp(prog, prog2, prog_size) == 0, "identical");

    free(prog2);
    ddc_builder_destroy(b2);
    free(prog);
    ddc_builder_destroy(b);
    PASS;
}

/* ── JSON serializer tests ── */

static void
test_json_serialize_simple(void)
{
    TEST("json serialize simple program");
    ddc_register_builtin_block_types();
    ddc_register_builtin_io_types();

    ddc_builder_t * b = ddc_builder_create(NULL);
    ASSERT(b != NULL, "create builder");

    ddc_error_t err = ddc_builder_add_object(b, DDC_TYPE_ADD, 1, NULL, NULL);
    ASSERT(err == DDC_ERROR_NONE, "add ADD");

    err = ddc_builder_add_object(b, DDC_TYPE_END, 255, NULL, NULL);
    ASSERT(err == DDC_ERROR_NONE, "add END");

    size_t prog_size, state_size;
    void * prog = ddc_builder_build(b, &prog_size, &state_size);
    ASSERT(prog != NULL, "build");
    ddc_builder_destroy(b);

    ddc_serializer_t const * ser = ddc_json_serializer();
    ASSERT(ser != NULL, "get json serializer");

    bool ok = ser->save("/tmp/ddc_test_simple.json", prog, prog_size);
    ASSERT(ok, "save json");

    ddc_builder_t * b2 = ddc_builder_create(NULL);
    ASSERT(b2 != NULL, "create builder2");

    ok = ser->load("/tmp/ddc_test_simple.json", b2);
    ASSERT(ok, "load json");

    size_t p2s, s2s;
    void * prog2 = ddc_builder_build(b2, &p2s, &s2s);
    ASSERT(prog2 != NULL, "build2");

    ddc_context_t * ctx = ddc_context_create(NULL);
    ASSERT(ctx != NULL, "create context");

    err = ddc_init(ctx, prog2, p2s);
    ASSERT(err == DDC_ERROR_NONE, "init from json");

    ddc_program_run(ctx, dispatch_read_io, dispatch_write_io, ctx);
    ASSERT(ddc_error_get(ctx) == DDC_ERROR_NONE, "run from json");

    ddc_context_destroy(ctx);
    free(prog2);
    ddc_builder_destroy(b2);
    free(prog);
    PASS;
}

static bool
simple_call_populate(ddc_object_ctx_t * ctx, void * user_data)
{
    (void)user_data;
    ddc_call_config_t * cfg = ddc_add_config(ctx, sizeof(ddc_call_config_t));
    if (!cfg)
        return false;
    cfg->sub_id = 0;
    cfg->num_params = 0;
    return true;
}

static void
test_json_serialize_subroutine(void)
{
    TEST("json serialize program with subroutine");
    ddc_register_builtin_block_types();
    ddc_register_builtin_io_types();

    ddc_builder_t * b = ddc_builder_create(NULL);
    ASSERT(b != NULL, "create builder");

    /* CALL sub_id=0 */
    ddc_error_t err = ddc_builder_add_object(b, DDC_TYPE_CALL, 1, simple_call_populate, NULL);
    ASSERT(err == DDC_ERROR_NONE, "add CALL");

    err = ddc_builder_add_object(b, DDC_TYPE_END, 255, NULL, NULL);
    ASSERT(err == DDC_ERROR_NONE, "add END");

    /* Subroutine body: just RETURN */
    uint8_t ret_body[] = {
        1, 0, 0, 0, 12, 0, 0, 0, 201, 0, 0, 0,
    };
    err = ddc_builder_add_subroutine(b, 0, ret_body, sizeof(ret_body));
    ASSERT(err == DDC_ERROR_NONE, "add subroutine");

    size_t prog_size, state_size;
    void * prog = ddc_builder_build(b, &prog_size, &state_size);
    ASSERT(prog != NULL, "build");
    ddc_builder_destroy(b);

    ddc_serializer_t const * ser = ddc_json_serializer();
    bool ok = ser->save("/tmp/ddc_test_sub.json", prog, prog_size);
    ASSERT(ok, "save json");

    ddc_builder_t * b2 = ddc_builder_create(NULL);
    ok = ser->load("/tmp/ddc_test_sub.json", b2);
    ASSERT(ok, "load json");

    size_t p2s, s2s;
    void * prog2 = ddc_builder_build(b2, &p2s, &s2s);
    ASSERT(prog2 != NULL, "build2");

    ddc_context_t * ctx = ddc_context_create(NULL);
    err = ddc_init(ctx, prog2, p2s);
    ASSERT(err == DDC_ERROR_NONE, "init");

    ddc_program_run(ctx, dispatch_read_io, dispatch_write_io, ctx);
    ASSERT(ddc_error_get(ctx) == DDC_ERROR_NONE, "run");

    ddc_context_destroy(ctx);
    free(prog2);
    ddc_builder_destroy(b2);
    free(prog);
    PASS;
}

static void
test_json_serialize_auto_end(void)
{
    TEST("json serialize auto-inserts END when missing");
    ddc_register_builtin_block_types();
    ddc_register_builtin_io_types();

    /* Write a JSON file with an ADD block (needs 3 branch IO) but no END */
    struct json_object * root = json_object_new_object();
    struct json_object * prog_obj = json_object_new_object();
    struct json_object * blocks = json_object_new_array();

    json_object_object_add(root, "program", prog_obj);
    json_object_object_add(prog_obj, "blocks", blocks);

    struct json_object * block = json_object_new_object();
    json_object_object_add(block, "type", json_object_new_string("add"));
    json_object_object_add(block, "sequence", json_object_new_int64(1));

    struct json_object * io_array = json_object_new_array();
    for (int i = 0; i < 3; i++)
    {
        struct json_object * ref = json_object_new_object();
        json_object_object_add(ref, "type", json_object_new_string("branch"));
        json_object_object_add(ref, "instance", json_object_new_int64(0));
        json_object_array_add(io_array, ref);
    }
    json_object_object_add(block, "io", io_array);
    json_object_object_add(block, "config", NULL);
    json_object_array_add(blocks, block);

    int save_ok = json_object_to_file_ext("/tmp/ddc_test_no_end.json", root, JSON_C_TO_STRING_PRETTY);
    json_object_put(root);
    ASSERT(save_ok == 0, "write json without end");

    ddc_serializer_t const * ser = ddc_json_serializer();
    ddc_builder_t * b = ddc_builder_create(NULL);
    bool ok = ser->load("/tmp/ddc_test_no_end.json", b);
    ASSERT(ok, "load json without end");

    size_t psize, ssize;
    void * prog = ddc_builder_build(b, &psize, &ssize);
    ASSERT(prog != NULL, "build");

    /* Verify END was inserted by checking the binary */
    ddc_block_header_t const * last = NULL;
    uint8_t const * pos = (uint8_t const *)prog;
    uint8_t const * end = pos + psize;
    while (pos + sizeof(ddc_block_header_t) <= end)
    {
        ddc_block_header_t const * hdr = (ddc_block_header_t const *)pos;
        if (pos + hdr->length > end)
            break;
        last = hdr;
        pos += hdr->length;
    }
    ASSERT(last != NULL && last->type_id == DDC_END_TYPE_ID, "last block is END");

    ddc_context_t * ctx = ddc_context_create(NULL);
    ddc_error_t err = ddc_init(ctx, prog, psize);
    ASSERT(err == DDC_ERROR_NONE, "init");

    ddc_program_run(ctx, dispatch_read_io, dispatch_write_io, ctx);
    ASSERT(ddc_error_get(ctx) == DDC_ERROR_NONE, "run");

    ddc_context_destroy(ctx);
    free(prog);
    ddc_builder_destroy(b);
    PASS;
}

static bool
call_populate(ddc_object_ctx_t * ctx, void * user_data)
{
    (void)user_data;
    size_t cfg_size = sizeof(ddc_call_config_t) + 3 * sizeof(ddc_io_t);
    ddc_call_config_t * cfg = ddc_add_config(ctx, cfg_size);
    if (!cfg)
        return false;
    cfg->sub_id = 0;
    cfg->num_params = 3;

    cfg->params[0].io_id = 1;
    cfg->params[0].instance = 10;
    cfg->params[0].flags = 0;
    memset(cfg->params[0]._pad, 0, sizeof(cfg->params[0]._pad));

    cfg->params[1].io_id = 1;
    cfg->params[1].instance = 11;
    cfg->params[1].flags = 0;
    memset(cfg->params[1]._pad, 0, sizeof(cfg->params[1]._pad));

    cfg->params[2].io_id = 1;
    cfg->params[2].instance = 20;
    cfg->params[2].flags = 0;
    memset(cfg->params[2]._pad, 0, sizeof(cfg->params[2]._pad));
    return true;
}

static void
test_json_serialize_param_io(void)
{
    TEST("json serialize param io routing");
    ddc_register_builtin_block_types();
    ddc_register_builtin_io_types();

    ddc_find_io_type(1)->write(NULL, 10, 5);
    ddc_find_io_type(1)->write(NULL, 11, 7);

    ddc_builder_t * b = ddc_builder_create(NULL);
    ASSERT(b != NULL, "create builder");

    ddc_error_t err = ddc_builder_add_object(b, DDC_TYPE_CALL, 1, call_populate, NULL);
    ASSERT(err == DDC_ERROR_NONE, "add CALL");

    err = ddc_builder_add_object(b, DDC_TYPE_END, 255, NULL, NULL);
    ASSERT(err == DDC_ERROR_NONE, "add END");

    uint8_t sub_body[] = {
        /* ADD block with param IO */
        10, 0, 0, 0, 48, 0, 0, 0, 23, 0, 0, 0,
        50, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        50, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0,
        50, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0,
        /* RETURN */
        11, 0, 0, 0, 12, 0, 0, 0, 201, 0, 0, 0,
    };
    err = ddc_builder_add_subroutine(b, 0, sub_body, sizeof(sub_body));
    ASSERT(err == DDC_ERROR_NONE, "add subroutine");

    size_t prog_size, state_size;
    void * prog = ddc_builder_build(b, &prog_size, &state_size);
    ASSERT(prog != NULL, "build");
    ddc_builder_destroy(b);

    ddc_serializer_t const * ser = ddc_json_serializer();
    bool ok = ser->save("/tmp/ddc_test_param.json", prog, prog_size);
    ASSERT(ok, "save json");

    ddc_builder_t * b2 = ddc_builder_create(NULL);
    ok = ser->load("/tmp/ddc_test_param.json", b2);
    ASSERT(ok, "load json");

    size_t p2s, s2s;
    void * prog2 = ddc_builder_build(b2, &p2s, &s2s);
    ASSERT(prog2 != NULL, "build2");

    ddc_context_t * ctx = ddc_context_create(NULL);
    err = ddc_init(ctx, prog2, p2s);
    ASSERT(err == DDC_ERROR_NONE, "init");

    ddc_program_run(ctx, dispatch_read_io, dispatch_write_io, ctx);
    ASSERT(ddc_error_get(ctx) == DDC_ERROR_NONE, "no error");
    ASSERT(ddc_find_io_type(1)->read(NULL, 20) == 12, "param IO routed 5+7=12");

    ddc_context_destroy(ctx);
    free(prog2);
    ddc_builder_destroy(b2);
    free(prog);
    PASS;
}

void
test_suite_serialize(void)
{
    test_raw_serialize_save_load();
    test_raw_serialize_empty();
    test_json_serialize_simple();
    test_json_serialize_subroutine();
    test_json_serialize_auto_end();
    test_json_serialize_param_io();
}
