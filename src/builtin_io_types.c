#include "ddc/registry.h"

extern ddc_io_type_t const * ddc_constant_io_type(void);
extern ddc_io_type_t const * ddc_branch_io_type(void);
extern ddc_io_type_t const * ddc_logical_ai_io_type(void);
extern ddc_io_type_t const * ddc_logical_di_io_type(void);
extern ddc_io_type_t const * ddc_logical_do_io_type(void);
extern ddc_io_type_t const * ddc_logical_ao_io_type(void);
extern ddc_io_type_t const * ddc_param_io_type(void);

void
ddc_register_builtin_io_types(void)
{
    ddc_register_io_type(ddc_constant_io_type());
    ddc_register_io_type(ddc_branch_io_type());
    ddc_register_io_type(ddc_logical_ai_io_type());
    ddc_register_io_type(ddc_logical_di_io_type());
    ddc_register_io_type(ddc_logical_do_io_type());
    ddc_register_io_type(ddc_logical_ao_io_type());
    ddc_register_io_type(ddc_param_io_type());
}
