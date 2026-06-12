#include "ddc/registry.h"
#include "ddc/types.h"

/* Old pattern: block type accessor functions */
extern ddc_block_type_t const * ddc_block_type_end(void);
extern ddc_block_type_t const * ddc_block_type_two_input_and(void);
extern ddc_block_type_t const * ddc_block_type_two_input_or(void);
extern ddc_block_type_t const * ddc_block_type_xor(void);
extern ddc_block_type_t const * ddc_block_type_not(void);
extern ddc_block_type_t const * ddc_block_type_add(void);
extern ddc_block_type_t const * ddc_block_type_subtract(void);
extern ddc_block_type_t const * ddc_block_type_multiply(void);
extern ddc_block_type_t const * ddc_block_type_divide(void);
extern ddc_block_type_t const * ddc_block_type_abs(void);
extern ddc_block_type_t const * ddc_block_type_negate(void);
extern ddc_block_type_t const * ddc_block_type_equals(void);
extern ddc_block_type_t const * ddc_block_type_counter(void);
extern ddc_block_type_t const * ddc_block_type_flipflop(void);
extern ddc_block_type_t const * ddc_block_type_dom(void);
extern ddc_block_type_t const * ddc_block_type_dob(void);
extern ddc_block_type_t const * ddc_block_type_oneshot(void);
extern ddc_block_type_t const * ddc_block_type_limit(void);
extern ddc_block_type_t const * ddc_block_type_scale(void);

/* New pattern: self-registration functions */
extern ddc_error_t ddc_register_four_input_and(void);
extern ddc_error_t ddc_register_four_input_or(void);
extern ddc_error_t ddc_register_two_input_min(void);

/* New pattern: self-registration functions */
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
extern ddc_block_type_t const * ddc_block_type_call(void);
extern ddc_block_type_t const * ddc_block_type_return(void);
extern ddc_block_type_t const * ddc_block_type_subroutine(void);

static ddc_error_t
register_one(ddc_block_type_t const * t)
{
    return ddc_register_block_type(t);
}

void
ddc_register_builtin_block_types(void)
{
    /* Old pattern blocks */
    register_one(ddc_block_type_end());
    register_one(ddc_block_type_two_input_and());
    register_one(ddc_block_type_two_input_or());
    register_one(ddc_block_type_xor());
    register_one(ddc_block_type_not());
    register_one(ddc_block_type_add());
    register_one(ddc_block_type_subtract());
    register_one(ddc_block_type_multiply());
    register_one(ddc_block_type_divide());
    register_one(ddc_block_type_abs());
    register_one(ddc_block_type_negate());
    register_one(ddc_block_type_equals());
    register_one(ddc_block_type_counter());
    register_one(ddc_block_type_flipflop());
    register_one(ddc_block_type_dom());
    register_one(ddc_block_type_dob());
    register_one(ddc_block_type_oneshot());
    register_one(ddc_block_type_limit());
    register_one(ddc_block_type_scale());

    /* New pattern blocks */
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
    register_one(ddc_block_type_call());
    register_one(ddc_block_type_return());
    register_one(ddc_block_type_subroutine());
}
