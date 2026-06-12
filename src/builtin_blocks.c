#include "ddc/registry.h"
#include "ddc/types.h"

/* Self-registration functions for all built-in block types */

/* Old-pattern blocks (now self-registering) */
extern ddc_error_t ddc_register_end(void);
extern ddc_error_t ddc_register_two_input_and(void);
extern ddc_error_t ddc_register_two_input_or(void);
extern ddc_error_t ddc_register_xor(void);
extern ddc_error_t ddc_register_not(void);
extern ddc_error_t ddc_register_add(void);
extern ddc_error_t ddc_register_subtract(void);
extern ddc_error_t ddc_register_multiply(void);
extern ddc_error_t ddc_register_divide(void);
extern ddc_error_t ddc_register_abs(void);
extern ddc_error_t ddc_register_negate(void);
extern ddc_error_t ddc_register_equals(void);
extern ddc_error_t ddc_register_counter(void);
extern ddc_error_t ddc_register_flipflop(void);
extern ddc_error_t ddc_register_dom(void);
extern ddc_error_t ddc_register_dob(void);
extern ddc_error_t ddc_register_oneshot(void);
extern ddc_error_t ddc_register_limit(void);
extern ddc_error_t ddc_register_scale(void);

/* New-pattern blocks (already self-registering) */
extern ddc_error_t ddc_register_four_input_and(void);
extern ddc_error_t ddc_register_four_input_or(void);
extern ddc_error_t ddc_register_two_input_min(void);
extern ddc_error_t ddc_register_two_input_max(void);
extern ddc_error_t ddc_register_four_input_min(void);
extern ddc_error_t ddc_register_four_input_max(void);
extern ddc_error_t ddc_register_comparator(void);
extern ddc_error_t ddc_register_switch(void);
extern ddc_error_t ddc_register_transfer(void);
extern ddc_error_t ddc_register_bit(void);
extern ddc_error_t ddc_register_shift(void);
extern ddc_error_t ddc_register_step(void);
extern ddc_error_t ddc_register_sine(void);
extern ddc_error_t ddc_register_square_root(void);
extern ddc_error_t ddc_register_atan2(void);
extern ddc_error_t ddc_register_tracker(void);
extern ddc_error_t ddc_register_transform(void);
extern ddc_error_t ddc_register_string(void);
extern ddc_error_t ddc_register_itoa(void);
extern ddc_error_t ddc_register_rate_limit(void);
extern ddc_error_t ddc_register_exit(void);

/* Subroutine blocks */
extern ddc_error_t ddc_register_call(void);
extern ddc_error_t ddc_register_return(void);
extern ddc_error_t ddc_register_subroutine(void);

void
ddc_register_builtin_block_types(void)
{
    /* Old-pattern blocks */
    ddc_register_end();
    ddc_register_two_input_and();
    ddc_register_two_input_or();
    ddc_register_xor();
    ddc_register_not();
    ddc_register_add();
    ddc_register_subtract();
    ddc_register_multiply();
    ddc_register_divide();
    ddc_register_abs();
    ddc_register_negate();
    ddc_register_equals();
    ddc_register_counter();
    ddc_register_flipflop();
    ddc_register_dom();
    ddc_register_dob();
    ddc_register_oneshot();
    ddc_register_limit();
    ddc_register_scale();

    /* New-pattern blocks */
    ddc_register_four_input_and();
    ddc_register_four_input_or();
    ddc_register_two_input_min();
    ddc_register_two_input_max();
    ddc_register_four_input_min();
    ddc_register_four_input_max();
    ddc_register_comparator();
    ddc_register_switch();
    ddc_register_transfer();
    ddc_register_bit();
    ddc_register_shift();
    ddc_register_step();
    ddc_register_sine();
    ddc_register_square_root();
    ddc_register_atan2();
    ddc_register_tracker();
    ddc_register_transform();
    ddc_register_string();
    ddc_register_itoa();
    ddc_register_rate_limit();
    ddc_register_exit();

    /* Subroutine blocks */
    ddc_register_call();
    ddc_register_return();
    ddc_register_subroutine();
}
