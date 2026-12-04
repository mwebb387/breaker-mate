#ifndef BREAKERMATE_TEST_ASSERT_H
#define BREAKERMATE_TEST_ASSERT_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static inline void test_fail(const char *file, int line, const char *expression) {
    fprintf(stderr, "%s:%d: assertion failed: %s\n", file, line, expression);
    exit(EXIT_FAILURE);
}

#define TEST_ASSERT(expression)                                                                    \
    do {                                                                                           \
        if (!(expression)) {                                                                       \
            test_fail(__FILE__, __LINE__, #expression);                                            \
        }                                                                                          \
    } while (0)

#define TEST_ASSERT_STR_EQ(actual, expected)                                                       \
    do {                                                                                           \
        const char *test_actual_ = (actual);                                                       \
        const char *test_expected_ = (expected);                                                   \
        if (strcmp(test_actual_, test_expected_) != 0) {                                           \
            fprintf(stderr, "%s:%d: expected \"%s\" but got \"%s\"\n", __FILE__, __LINE__,         \
                    test_expected_, test_actual_);                                                 \
            exit(EXIT_FAILURE);                                                                    \
        }                                                                                          \
    } while (0)

#endif
