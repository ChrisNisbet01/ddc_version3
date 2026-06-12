#pragma once

#include "ddc/types.h"

#define DDC_TYPE_END                255
#define DDC_TYPE_TWO_IN_AND         10
#define DDC_TYPE_TWO_IN_OR          11
#define DDC_TYPE_FOUR_IN_OR         12
#define DDC_TYPE_FOUR_IN_AND        13
#define DDC_TYPE_XOR                14
#define DDC_TYPE_NOT                15
#define DDC_TYPE_EQUALS             16
#define DDC_TYPE_ONESHOT            19
#define DDC_TYPE_COMPARATOR         22
#define DDC_TYPE_ADD                23
#define DDC_TYPE_SUBTRACT           24
#define DDC_TYPE_SWITCH             25
#define DDC_TYPE_SINE               26
#define DDC_TYPE_COSINE             27
#define DDC_TYPE_ATAN2              28
#define DDC_TYPE_SQUARE_ROOT        29
#define DDC_TYPE_ABS                31
#define DDC_TYPE_TRANSFER           32
#define DDC_TYPE_NEGATE             33
#define DDC_TYPE_DOM                34
#define DDC_TYPE_DOB                35
#define DDC_TYPE_FLIPFLOP           36
#define DDC_TYPE_MULTIPLY           38
#define DDC_TYPE_DIVIDE             39
#define DDC_TYPE_SCALE              41
#define DDC_TYPE_LIMIT              44
#define DDC_TYPE_COUNTER            45
#define DDC_TYPE_UP_RATE_LIMIT      46
#define DDC_TYPE_DOWN_RATE_LIMIT    47
#define DDC_TYPE_BIT                48
#define DDC_TYPE_TWO_IN_BITWISE_AND 50
#define DDC_TYPE_TWO_IN_BITWISE_OR  51
#define DDC_TYPE_BITWISE_NOT        52
#define DDC_TYPE_BITWISE_XOR        54
#define DDC_TYPE_SHIFT_LEFT         55
#define DDC_TYPE_SHIFT_RIGHT        56
#define DDC_TYPE_STEP               57
#define DDC_TYPE_TRANSFORM          60
#define DDC_TYPE_TRANSFORM2         61
#define DDC_TYPE_GATED_TRANSFER     62
#define DDC_TYPE_STRING             70
#define DDC_TYPE_ITOA               73
#define DDC_TYPE_TWO_IN_MIN         80
#define DDC_TYPE_TWO_IN_MAX         81
#define DDC_TYPE_FOUR_IN_MIN        82
#define DDC_TYPE_FOUR_IN_MAX        83
#define DDC_TYPE_EXIT               99
#define DDC_TYPE_TRACKER            114

#define DDC_TYPE_CALL              200
#define DDC_TYPE_RETURN            201
#define DDC_TYPE_SUBROUTINE        202
