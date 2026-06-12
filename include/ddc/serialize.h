#pragma once

#include "ddc/errors.h"
#include "ddc/types.h"

typedef struct ddc_builder ddc_builder_t;

typedef struct ddc_serializer
{
    char const * name;
    char const * file_ext;
    bool (*save)(char const * filename, void const * program, size_t size);
    bool (*load)(char const * filename, ddc_builder_t * builder);
} ddc_serializer_t;

ddc_error_t ddc_register_serializer(ddc_serializer_t const * s);
ddc_serializer_t const * ddc_find_serializer(char const * name);
ddc_serializer_t const * ddc_find_serializer_by_ext(char const * ext);
size_t ddc_serializer_count(void);
