#include "ddc/registry.h"

#include "ddc/serialize.h"
#include "ddc/types.h"

#include <string.h>

static ddc_block_type_t block_registry[DDC_MAX_BLOCK_TYPES];
static size_t block_count;

static ddc_io_type_t io_registry[DDC_MAX_IO_TYPES];
static size_t io_count;

ddc_error_t
ddc_register_block_type(ddc_block_type_t const * type)
{
    if (block_count >= DDC_MAX_BLOCK_TYPES)
        return DDC_ERROR_TOO_MANY_BLOCKS;
    if (ddc_find_block_type(type->type_id) != NULL)
        return DDC_ERROR_GENERAL;
    block_registry[block_count++] = *type;
    return DDC_ERROR_NONE;
}

ddc_block_type_t const *
ddc_find_block_type(ddc_type_id_t type_id)
{
    for (size_t i = 0; i < block_count; i++)
        if (block_registry[i].type_id == type_id)
            return &block_registry[i];
    return NULL;
}

size_t
ddc_block_type_count(void)
{
    return block_count;
}

ddc_block_type_t const *
ddc_find_block_type_by_name(char const * name)
{
    for (size_t i = 0; i < block_count; i++)
        if (strcmp(block_registry[i].name, name) == 0)
            return &block_registry[i];
    return NULL;
}

ddc_error_t
ddc_register_io_type(ddc_io_type_t const * type)
{
    if (io_count >= DDC_MAX_IO_TYPES)
        return DDC_ERROR_TOO_MANY_IO;
    if (ddc_find_io_type(type->io_id) != NULL)
        return DDC_ERROR_GENERAL;
    io_registry[io_count++] = *type;
    return DDC_ERROR_NONE;
}

ddc_io_type_t const *
ddc_find_io_type(ddc_io_id_t io_id)
{
    for (size_t i = 0; i < io_count; i++)
        if (io_registry[i].io_id == io_id)
            return &io_registry[i];
    return NULL;
}

size_t
ddc_io_type_count(void)
{
    return io_count;
}

ddc_io_type_t const *
ddc_find_io_type_by_name(char const * name)
{
    for (size_t i = 0; i < io_count; i++)
        if (strcmp(io_registry[i].name, name) == 0)
            return &io_registry[i];
    return NULL;
}

static ddc_serializer_t serializer_registry[DDC_MAX_SERIALIZERS];
static size_t serializer_count;

ddc_error_t
ddc_register_serializer(ddc_serializer_t const * s)
{
    if (serializer_count >= DDC_MAX_SERIALIZERS)
        return DDC_ERROR_TOO_MANY_IO;
    serializer_registry[serializer_count++] = *s;
    return DDC_ERROR_NONE;
}

ddc_serializer_t const *
ddc_find_serializer(char const * name)
{
    for (size_t i = 0; i < serializer_count; i++)
        if (strcmp(serializer_registry[i].name, name) == 0)
            return &serializer_registry[i];
    return NULL;
}

ddc_serializer_t const *
ddc_find_serializer_by_ext(char const * ext)
{
    for (size_t i = 0; i < serializer_count; i++)
        if (strcmp(serializer_registry[i].file_ext, ext) == 0)
            return &serializer_registry[i];
    return NULL;
}

size_t
ddc_serializer_count(void)
{
    return serializer_count;
}
