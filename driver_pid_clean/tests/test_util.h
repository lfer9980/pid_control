/* Minimal assert helpers for host tests (no framework needed). */
#ifndef TEST_UTIL_H
#define TEST_UTIL_H

#include <math.h>
#include <stdio.h>

static int g_checks;
static int g_failures;

#define CHECK(cond)                                                        \
    do {                                                                   \
        g_checks++;                                                        \
        if (!(cond)) {                                                     \
            g_failures++;                                                  \
            printf("  FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);       \
        }                                                                  \
    } while (0)

#define CHECK_NEAR(actual, expected, tol)                                  \
    do {                                                                   \
        g_checks++;                                                        \
        double a_ = (actual), e_ = (expected);                             \
        if (!(fabs(a_ - e_) <= (tol))) {                                   \
            g_failures++;                                                  \
            printf("  FAIL %s:%d: %s = %.7g, expected %.7g (tol %g)\n",    \
                   __FILE__, __LINE__, #actual, a_, e_, (double)(tol));    \
        }                                                                  \
    } while (0)

#define TEST_SUMMARY(name)                                                 \
    (printf("%-20s %5d checks, %d failures -> %s\n", name, g_checks,       \
            g_failures, g_failures ? "FAIL" : "OK"),                       \
     g_failures ? 1 : 0)

#endif
