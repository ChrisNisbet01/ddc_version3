#pragma once

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

#define DDC_USER_BLOCK_TYPE_BASE 1000
#define DDC_USER_IO_TYPE_BASE    50

#define DDC_MAX_BLOCK_TYPES 128
#define DDC_MAX_IO_TYPES     64
#define DDC_MAX_SERIALIZERS   8

#define DDC_BRANCH_COUNT 32

#define DDC_IO_PARAM              50

#define DDC_MAX_CALL_DEPTH         8
#define DDC_MAX_SUBROUTINES       32
#define DDC_MAX_IO_PARAMS         16

typedef uint32_t ddc_type_id_t;
typedef uint8_t  ddc_io_id_t;
typedef uint32_t ddc_instance_t;
typedef uint8_t  ddc_io_flags_t;

#define DDC_IO_FLAG_NONE   0
#define DDC_IO_FLAG_NOT    1
#define DDC_IO_FLAG_NEGATE 2

typedef struct ddc_io
{
    ddc_io_id_t     io_id;
    ddc_instance_t  instance;
    ddc_io_flags_t  flags;
    uint8_t         _pad[3];
} ddc_io_t;

typedef struct ddc_block_header
{
    uint32_t      sequence;
    uint32_t      length;
    ddc_type_id_t type_id;
} ddc_block_header_t;

#define DDC_END_TYPE_ID 255
