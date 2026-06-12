#include "context_private.h"
#include "ddc/builtin_types.h"
#include "ddc/ddc.h"
#include "test_harness.h"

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
test_basic_call_return(void)
{
    TEST("basic call and return");
    ddc_register_builtin_block_types();
    ddc_register_builtin_io_types();

    uint8_t prog[] = {
        /* CALL block */
        1,
        0,
        0,
        0, /* sequence = 1 */
        20,
        0,
        0,
        0, /* length = 20 */
        200,
        0,
        0,
        0, /* type_id = DDC_TYPE_CALL */
        0,
        0,
        0,
        0, /* sub_id = 0 */
        0, /* num_params = 0 */
        0,
        0,
        0, /* padding */

        /* END block */
        255,
        0,
        0,
        0, /* sequence = 255 */
        12,
        0,
        0,
        0, /* length = 12 */
        255,
        0,
        0,
        0, /* type_id = DDC_END_TYPE_ID */

        /* SUBROUTINE marker */
        0,
        0,
        0,
        0, /* sequence = 0 */
        16,
        0,
        0,
        0, /* length = 16 */
        202,
        0,
        0,
        0, /* type_id = DDC_TYPE_SUBROUTINE */
        0,
        0,
        0,
        0, /* sub_id = 0 */

        /* RETURN block */
        1,
        0,
        0,
        0, /* sequence = 1 */
        12,
        0,
        0,
        0, /* length = 12 */
        201,
        0,
        0,
        0, /* type_id = DDC_TYPE_RETURN */
    };

    ddc_context_t * ctx = ddc_context_create(NULL);
    ASSERT(ctx != NULL, "create");
    ddc_error_t err = ddc_init(ctx, prog, sizeof(prog));
    ASSERT(err == DDC_ERROR_NONE, "init");

    ddc_program_run(ctx, dispatch_read_io, dispatch_write_io, ctx);
    ASSERT(ddc_error_get(ctx) == DDC_ERROR_NONE, "no error after run");
    ddc_context_destroy(ctx);
    PASS;
}

static void
test_call_depth_exceeded(void)
{
    TEST("call depth exceeded");
    ddc_register_builtin_block_types();
    ddc_register_builtin_io_types();

    /* Self-recursive subroutine to hit DDC_MAX_CALL_DEPTH (8) */

    uint8_t prog[] = {
        /* CALL sub_id=0 */
        1,
        0,
        0,
        0,
        20,
        0,
        0,
        0,
        200,
        0,
        0,
        0,
        0,
        0,
        0,
        0,
        0,
        0,
        0,
        0,

        /* END */
        255,
        0,
        0,
        0,
        12,
        0,
        0,
        0,
        255,
        0,
        0,
        0,

        /* SUBROUTINE sub_id=0 */
        0,
        0,
        0,
        0,
        16,
        0,
        0,
        0,
        202,
        0,
        0,
        0,
        0,
        0,
        0,
        0,

        /* CALL sub_id=0 (self-recursive) */
        2,
        0,
        0,
        0,
        20,
        0,
        0,
        0,
        200,
        0,
        0,
        0,
        0,
        0,
        0,
        0,
        0,
        0,
        0,
        0,

        /* RETURN */
        3,
        0,
        0,
        0,
        12,
        0,
        0,
        0,
        201,
        0,
        0,
        0,
    };

    ddc_context_t * ctx = ddc_context_create(NULL);
    ASSERT(ctx != NULL, "create");
    ddc_error_t err = ddc_init(ctx, prog, sizeof(prog));
    ASSERT(err == DDC_ERROR_NONE, "init");

    ddc_program_run(ctx, dispatch_read_io, dispatch_write_io, ctx);
    ASSERT(ddc_error_get(ctx) == DDC_ERROR_CALL_DEPTH_EXCEEDED, "expected CALL_DEPTH_EXCEEDED");
    ddc_context_destroy(ctx);
    PASS;
}

static void
test_subroutine_not_found(void)
{
    TEST("subroutine not found");
    ddc_register_builtin_block_types();
    ddc_register_builtin_io_types();

    uint8_t prog[] = {
        /* CALL sub_id=99 (doesn't exist) */
        1,
        0,
        0,
        0,
        20,
        0,
        0,
        0,
        200,
        0,
        0,
        0,
        99,
        0,
        0,
        0,
        0,
        0,
        0,
        0,

        /* END */
        255,
        0,
        0,
        0,
        12,
        0,
        0,
        0,
        255,
        0,
        0,
        0,
    };

    ddc_context_t * ctx = ddc_context_create(NULL);
    ASSERT(ctx != NULL, "create");
    ddc_error_t err = ddc_init(ctx, prog, sizeof(prog));
    ASSERT(err == DDC_ERROR_NONE, "init");

    ddc_program_run(ctx, dispatch_read_io, dispatch_write_io, ctx);
    ASSERT(ddc_error_get(ctx) == DDC_ERROR_SUBROUTINE_NOT_FOUND, "expected SUBROUTINE_NOT_FOUND");
    ddc_context_destroy(ctx);
    PASS;
}

static void
test_return_without_call(void)
{
    TEST("return without call");
    ddc_register_builtin_block_types();
    ddc_register_builtin_io_types();

    uint8_t prog[] = {
        /* RETURN in main program area */
        0,
        0,
        0,
        0,
        12,
        0,
        0,
        0,
        201,
        0,
        0,
        0,

        /* END */
        255,
        0,
        0,
        0,
        12,
        0,
        0,
        0,
        255,
        0,
        0,
        0,
    };

    ddc_context_t * ctx = ddc_context_create(NULL);
    ASSERT(ctx != NULL, "create");
    ddc_error_t err = ddc_init(ctx, prog, sizeof(prog));
    ASSERT(err == DDC_ERROR_NONE, "init");

    ddc_program_run(ctx, dispatch_read_io, dispatch_write_io, ctx);
    ASSERT(ddc_error_get(ctx) == DDC_ERROR_RETURN_WITHOUT_CALL, "expected RETURN_WITHOUT_CALL");
    ddc_context_destroy(ctx);
    PASS;
}

static bool
call_populate_0(ddc_object_ctx_t * ctx, void * user_data)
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
test_builder_subroutine(void)
{
    TEST("builder subroutine");
    ddc_register_builtin_block_types();
    ddc_register_builtin_io_types();

    ddc_builder_t * b = ddc_builder_create(NULL);
    ASSERT(b != NULL, "create builder");

    ddc_error_t err = ddc_builder_add_object(b, DDC_TYPE_CALL, 1, call_populate_0, NULL);
    ASSERT(err == DDC_ERROR_NONE, "add CALL");

    err = ddc_builder_add_object(b, DDC_TYPE_END, 255, NULL, NULL);
    ASSERT(err == DDC_ERROR_NONE, "add END");

    uint8_t ret_body[] = {
        1,
        0,
        0,
        0,
        12,
        0,
        0,
        0,
        201,
        0,
        0,
        0,
    };
    err = ddc_builder_add_subroutine(b, 0, ret_body, sizeof(ret_body));
    ASSERT(err == DDC_ERROR_NONE, "add subroutine");

    size_t prog_size, state_size;
    void * prog = ddc_builder_build(b, &prog_size, &state_size);
    ASSERT(prog != NULL, "build");
    ddc_builder_destroy(b);

    ddc_context_t * ctx = ddc_context_create(NULL);
    ASSERT(ctx != NULL, "create context");
    err = ddc_init(ctx, prog, prog_size);
    ASSERT(err == DDC_ERROR_NONE, "init");

    ddc_program_run(ctx, dispatch_read_io, dispatch_write_io, ctx);
    ASSERT(ddc_error_get(ctx) == DDC_ERROR_NONE, "no error after run");

    ddc_context_destroy(ctx);
    free(prog);
    PASS;
}

static void
test_subroutine_with_add(void)
{
    TEST("subroutine with block execution");
    ddc_register_builtin_block_types();
    ddc_register_builtin_io_types();

    ddc_find_io_type(1)->write(NULL, 10, 3);
    ddc_find_io_type(1)->write(NULL, 11, 4);

    /* Main: CALL sub_id=0, END */
    /* Sub0: ADD(branch[10], branch[11] → branch[20]), RETURN */

    uint8_t prog[] = {
        /* CALL sub_id=0 */
        1,
        0,
        0,
        0,
        20,
        0,
        0,
        0,
        200,
        0,
        0,
        0,
        0,
        0,
        0,
        0,
        0,
        0,
        0,
        0,

        /* END */
        255,
        0,
        0,
        0,
        12,
        0,
        0,
        0,
        255,
        0,
        0,
        0,

        /* SUBROUTINE sub_id=0 */
        0,
        0,
        0,
        0,
        16,
        0,
        0,
        0,
        202,
        0,
        0,
        0,
        0,
        0,
        0,
        0,

        /* ADD block (type=23, num_io=3) */
        10,
        0,
        0,
        0, /* sequence = 10 */
        48,
        0,
        0,
        0, /* length = 12 + 3*12 = 48 */
        23,
        0,
        0,
        0, /* type_id = DDC_TYPE_ADD */
        /* io[0]: branch, instance=10 */
        1,
        0,
        0,
        0,
        10,
        0,
        0,
        0,
        0,
        0,
        0,
        0,
        /* io[1]: branch, instance=11 */
        1,
        0,
        0,
        0,
        11,
        0,
        0,
        0,
        0,
        0,
        0,
        0,
        /* io[2]: branch, instance=20 */
        1,
        0,
        0,
        0,
        20,
        0,
        0,
        0,
        0,
        0,
        0,
        0,

        /* RETURN */
        11,
        0,
        0,
        0,
        12,
        0,
        0,
        0,
        201,
        0,
        0,
        0,
    };

    ddc_context_t * ctx = ddc_context_create(NULL);
    ASSERT(ctx != NULL, "create");
    ddc_error_t err = ddc_init(ctx, prog, sizeof(prog));
    ASSERT(err == DDC_ERROR_NONE, "init");

    ddc_program_run(ctx, dispatch_read_io, dispatch_write_io, ctx);
    ASSERT(ddc_error_get(ctx) == DDC_ERROR_NONE, "no error");
    ASSERT(ddc_find_io_type(1)->read(NULL, 20) == 7, "subroutine ADD computed 3+4=7");

    ddc_context_destroy(ctx);
    PASS;
}

static void
test_param_io_routing(void)
{
    TEST("param io routing through call stack");
    ddc_register_builtin_block_types();
    ddc_register_builtin_io_types();

    ddc_find_io_type(1)->write(NULL, 10, 5);
    ddc_find_io_type(1)->write(NULL, 11, 7);

    /* Main: CALL sub_id=0 with params mapped to branch(10,11,20), END */
    /* Sub0: ADD(param(0), param(1) → param(2)), RETURN */

    uint8_t prog[] = {
        /* ---- CALL block ---- */
        1,
        0,
        0,
        0, /* sequence = 1 */
        56,
        0,
        0,
        0, /* length = 56 */
        200,
        0,
        0,
        0, /* type_id = CALL */

        /* config: sub_id=0, num_params=3, padding */
        0,
        0,
        0,
        0,
        3,
        0,
        0,
        0,

        /* params[0] = branch(10) */
        1,
        0,
        0,
        0,
        10,
        0,
        0,
        0,
        0,
        0,
        0,
        0,
        /* params[1] = branch(11) */
        1,
        0,
        0,
        0,
        11,
        0,
        0,
        0,
        0,
        0,
        0,
        0,
        /* params[2] = branch(20) */
        1,
        0,
        0,
        0,
        20,
        0,
        0,
        0,
        0,
        0,
        0,
        0,

        /* ---- END block ---- */
        255,
        0,
        0,
        0,
        12,
        0,
        0,
        0,
        255,
        0,
        0,
        0,

        /* ---- SUBROUTINE sub_id=0 ---- */
        0,
        0,
        0,
        0,
        16,
        0,
        0,
        0,
        202,
        0,
        0,
        0,
        0,
        0,
        0,
        0,

        /* ---- ADD block (param IO for inputs/output) ---- */
        10,
        0,
        0,
        0, /* sequence = 10 */
        48,
        0,
        0,
        0, /* length = 12 + 3*12 = 48 */
        23,
        0,
        0,
        0, /* type_id = ADD */

        /* io[0] = param(0) */
        50,
        0,
        0,
        0,
        0,
        0,
        0,
        0,
        0,
        0,
        0,
        0,
        /* io[1] = param(1) */
        50,
        0,
        0,
        0,
        1,
        0,
        0,
        0,
        0,
        0,
        0,
        0,
        /* io[2] = param(2) */
        50,
        0,
        0,
        0,
        2,
        0,
        0,
        0,
        0,
        0,
        0,
        0,

        /* ---- RETURN block ---- */
        11,
        0,
        0,
        0,
        12,
        0,
        0,
        0,
        201,
        0,
        0,
        0,
    };

    ddc_context_t * ctx = ddc_context_create(NULL);
    ASSERT(ctx != NULL, "create");
    ddc_error_t err = ddc_init(ctx, prog, sizeof(prog));
    ASSERT(err == DDC_ERROR_NONE, "init");

    ddc_program_run(ctx, dispatch_read_io, dispatch_write_io, ctx);
    ASSERT(ddc_error_get(ctx) == DDC_ERROR_NONE, "no error");
    ASSERT(ddc_find_io_type(1)->read(NULL, 20) == 12, "param IO routed 5+7=12");

    ddc_context_destroy(ctx);
    PASS;
}

void
test_suite_subroutines(void)
{
    test_basic_call_return();
    test_call_depth_exceeded();
    test_subroutine_not_found();
    test_return_without_call();
    test_builder_subroutine();
    test_subroutine_with_add();
    test_param_io_routing();
}
