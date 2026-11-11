/**
 * @file test_check.h
 * @brief Minimal check macros for the efsm tests.
 *
 * @details Each test program is a single C file that includes this header,
 * calls its test functions with RUN_TEST() and returns test_report() from
 * `main()`. CHECK() records a failure and continues, so one run reports every
 * failed check. Unlike `assert()`, it does not depend on `NDEBUG`.
 *
 * CTest runs each test program and reports it as passed when it returns
 * `EXIT_SUCCESS`, that is, when no check failed.
 *
 * @author Fabiano D'Acunti
 */

#ifndef TEST_CHECK_H
#define TEST_CHECK_H

#include <stdio.h>
#include <stdlib.h>

/** Number of failed checks in the current test program. */
static int test_failures = 0;

/** Number of checks executed in the current test program. */
static int test_checks = 0;

/**
 * @brief Checks that a condition is true; prints the file, line and condition
 *        when it is false.
 * @param cond Condition expected to be true.
 */
#define CHECK(cond)                                                            \
    do                                                                         \
    {                                                                          \
        ++test_checks;                                                         \
        if (!(cond))                                                           \
        {                                                                      \
            ++test_failures;                                                   \
            fprintf(stderr, "%s:%d: check failed: %s\n", __FILE__, __LINE__,   \
                    #cond);                                                    \
        }                                                                      \
    } while (0)

/**
 * @brief Prints the name of a test function and runs it.
 * @param fn Test function taking no arguments and returning nothing.
 */
#define RUN_TEST(fn)                                                           \
    do                                                                         \
    {                                                                          \
        printf("RUN  %s\n", #fn);                                              \
        fn();                                                                  \
    } while (0)

/**
 * @brief Prints the summary of the current test program.
 * @return `EXIT_SUCCESS` if every check passed, `EXIT_FAILURE` otherwise.
 */
static int test_report(void)
{
    printf("%d checks, %d failed\n", test_checks, test_failures);
    return (test_failures == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}

#endif /* TEST_CHECK_H */
