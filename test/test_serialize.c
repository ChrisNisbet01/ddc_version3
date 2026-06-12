#include "ddc/builtin_types.h"
#include "ddc/ddc.h"
#include "ddc/serialize.h"
#include "test_harness.h"

/* Declared in serialize_raw.c */
extern ddc_serializer_t const * ddc_raw_serializer(void);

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

void
test_suite_serialize(void)
{
    test_raw_serialize_save_load();
    test_raw_serialize_empty();
}
