#include "test_harness.h"

extern void test_suite_basic(void);
extern void test_suite_serialize(void);

int main(void)
{
    RUN_SUITE(test_suite_basic);
    RUN_SUITE(test_suite_serialize);
    return test_summary();
}
