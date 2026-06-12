#include "ddc/builtin_types.h"
#include "ddc/ddc.h"
#include "test_harness.h"

static int32_t test_io_values[256];

static int32_t
test_read_io(void * arg, ddc_io_t const * io)
{
    (void)arg;
    return test_io_values[io->instance];
}

static void
test_write_io(void * arg, ddc_io_t const * io, int32_t value)
{
    (void)arg;
    test_io_values[io->instance] = value;
}

static void
test_builder_build_run(void)
{
    TEST("builder build and run");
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
    ASSERT(prog_size > 0, "program size > 0");
    ddc_builder_destroy(b);

    ddc_context_t * ctx = ddc_context_create(NULL);
    ASSERT(ctx != NULL, "context create");

    err = ddc_init(ctx, prog, prog_size);
    ASSERT(err == DDC_ERROR_NONE, "init");

    ddc_program_run(ctx, test_read_io, test_write_io, NULL);
    /* No crash = success */
    ddc_context_destroy(ctx);
    free(prog);
    PASS;
}

static void
test_context_create_destroy(void)
{
    TEST("context create/destroy");
    ddc_context_t * ctx = ddc_context_create(NULL);
    ASSERT(ctx != NULL, "create");
    ddc_context_destroy(ctx);
    PASS;
}

static void
test_init_empty(void)
{
    TEST("init with end-only program");
    ddc_register_builtin_block_types();
    ddc_context_t * ctx = ddc_context_create(NULL);
    ASSERT(ctx != NULL, "create");

    uint8_t prog[] = {
        0,
        0,
        0,
        0, /* sequence = 0 */
        8,
        0,
        0,
        0, /* length = 8 */
        255,
        0,
        0,
        0, /* type_id = END (255) */
    };
    ddc_error_t err = ddc_init(ctx, prog, sizeof(prog));
    ASSERT(err == DDC_ERROR_NONE, "init end-only");
    ddc_context_destroy(ctx);
    PASS;
}

static void
test_error_get_set(void)
{
    TEST("error get/set");
    ddc_context_t * ctx = ddc_context_create(NULL);
    ASSERT(ctx != NULL, "create");

    ASSERT(ddc_error_get(ctx) == DDC_ERROR_NONE, "initial error");
    ddc_error_set(ctx, DDC_ERROR_GENERAL);
    ASSERT(ddc_error_get(ctx) == DDC_ERROR_GENERAL, "after set");
    ddc_context_destroy(ctx);
    PASS;
}

static void
test_registry(void)
{
    TEST("registry operations");
    ddc_register_builtin_block_types();

    ddc_block_type_t const * t = ddc_find_block_type(DDC_TYPE_ADD);
    ASSERT(t != NULL, "find ADD type");
    ASSERT(t->type_id == DDC_TYPE_ADD, "type id");
    ASSERT(t->num_io == 3, "ADD has 3 IO");

    t = ddc_find_block_type(9999);
    ASSERT(t == NULL, "unknown type returns NULL");

    ASSERT(ddc_block_type_count() > 0, "block count > 0");
    PASS;
}

void
test_suite_basic(void)
{
    test_builder_build_run();
    test_context_create_destroy();
    test_init_empty();
    test_error_get_set();
    test_registry();
}
