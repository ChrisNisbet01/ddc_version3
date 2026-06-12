#include "ddc/builder.h"
#include "ddc/builtin_types.h"
#include "ddc/ddc.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int32_t
read_io_cb(void * arg, ddc_io_t const * io)
{
    (void)arg;
    ddc_io_type_t const * t = ddc_find_io_type(io->io_id);
    if (!t)
        return 0;
    return t->read(t->io_ctx, io->instance);
}

static void
write_io_cb(void * arg, ddc_io_t const * io, int32_t value)
{
    (void)arg;
    ddc_io_type_t const * t = ddc_find_io_type(io->io_id);
    if (!t)
        return;
    t->write(t->io_ctx, io->instance, value);
}

int
main(int argc, char ** argv)
{
    ddc_register_builtin_io_types();
    ddc_register_builtin_block_types();

    if (argc > 1)
    {
        ddc_context_t * ctx = ddc_context_create(NULL);
        if (!ctx)
        {
            fprintf(stderr, "failed to create context\n");
            return 1;
        }

        FILE * f = fopen(argv[1], "rb");
        if (!f)
        {
            perror("fopen");
            return 1;
        }
        fseek(f, 0, SEEK_END);
        long sz = ftell(f);
        fseek(f, 0, SEEK_SET);
        void * prog = malloc((size_t)sz);
        fread(prog, 1, (size_t)sz, f);
        fclose(f);

        ddc_error_t err = ddc_init(ctx, prog, (size_t)sz);
        if (err != DDC_ERROR_NONE)
        {
            fprintf(stderr, "init error: %d\n", err);
            free(prog);
            ddc_context_destroy(ctx);
            return 1;
        }

        for (int i = 0; i < 100; i++)
        {
            ddc_program_run(ctx, read_io_cb, write_io_cb, NULL);
        }

        free(prog);
        ddc_context_destroy(ctx);
        return 0;
    }

    ddc_builder_t * b = ddc_builder_create(NULL);
    if (!b)
    {
        fprintf(stderr, "failed to create builder\n");
        return 1;
    }

    ddc_builder_add_object(b, DDC_TYPE_ADD, 1, NULL, NULL);
    ddc_builder_add_object(b, DDC_TYPE_END, 255, NULL, NULL);

    size_t prog_size, state_size;
    void * prog = ddc_builder_build(b, &prog_size, &state_size);
    ddc_builder_destroy(b);

    ddc_context_t * ctx = ddc_context_create(NULL);
    ddc_error_t err = ddc_init(ctx, prog, prog_size);
    if (err != DDC_ERROR_NONE)
    {
        fprintf(stderr, "init error: %d\n", err);
        free(prog);
        ddc_context_destroy(ctx);
        return 1;
    }

    ddc_program_run(ctx, read_io_cb, write_io_cb, NULL);
    printf("ok\n");

    free(prog);
    ddc_context_destroy(ctx);
    return 0;
}
