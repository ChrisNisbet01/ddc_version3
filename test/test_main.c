#include "test_harness.h"

extern void test_suite_basic(void);
extern void test_suite_serialize(void);
extern void test_suite_subroutines(void);

int main(void)
{
    RUN_SUITE(test_suite_basic);
    RUN_SUITE(test_suite_serialize);
    RUN_SUITE(test_suite_subroutines);
    return test_summary();
}
