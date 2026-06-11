#include "ddc/allocator.h"
#include <stdlib.h>

static void *default_alloc(size_t size, void *user) {
    (void)user;
    return malloc(size);
}

static void default_free(void *ptr, void *user) {
    (void)user;
    free(ptr);
}

ddc_allocator_t const ddc_allocator_default = {
    .alloc = default_alloc,
    .free  = default_free,
    .user  = NULL
};
