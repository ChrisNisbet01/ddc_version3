#pragma once

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern int tests_run;
extern int tests_failed;
extern int tests_passed;

#define TEST(name)                                                                                                     \
    do                                                                                                                 \
    {                                                                                                                  \
        printf("  TEST: %s ... ", name);                                                                               \
        fflush(stdout);                                                                                                \
        tests_run++;                                                                                                   \
    } while (0)

#define PASS                                                                                                           \
    do                                                                                                                 \
    {                                                                                                                  \
        tests_passed++;                                                                                                \
        printf("PASS\n");                                                                                              \
    } while (0)
#define FAIL(msg)                                                                                                      \
    do                                                                                                                 \
    {                                                                                                                  \
        tests_failed++;                                                                                                \
        printf("FAIL: %s\n", msg);                                                                                     \
    } while (0)
#define ASSERT(cond, msg)                                                                                              \
    do                                                                                                                 \
    {                                                                                                                  \
        if (!(cond))                                                                                                   \
        {                                                                                                              \
            FAIL(msg);                                                                                                 \
            return;                                                                                                    \
        }                                                                                                              \
    } while (0)

#define RUN_SUITE(name)                                                                                                \
    do                                                                                                                 \
    {                                                                                                                  \
        printf("Suite: %s\n", #name);                                                                                  \
        name();                                                                                                        \
    } while (0)

static int
test_summary(void)
{
    printf("\n%d run, %d passed, %d failed\n", tests_run, tests_passed, tests_failed);
    return tests_failed > 0 ? EXIT_FAILURE : EXIT_SUCCESS;
}
