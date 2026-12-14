// Minimal test support: CHECK records a failure and continues; the test's exit code is
// the number of failures (capped), so CTest reports it.
#pragma once

#include <cstdio>

namespace simant_test {

inline int failures = 0;

inline void fail(const char* file, int line, const char* expression) {
    ++failures;
    std::fprintf(stderr, "%s:%d: CHECK failed: %s\n", file, line, expression);
}

inline int result() {
    if (failures == 0) {
        std::puts("ok");
    }
    return failures > 100 ? 100 : failures;
}

}  // namespace simant_test

#define CHECK(condition)                                               \
    do {                                                               \
        if (!(condition)) {                                            \
            simant_test::fail(__FILE__, __LINE__, #condition);         \
        }                                                              \
    } while (false)

#define CHECK_FAULT(expression) CHECK_THROWS(expression, simant::Fault)
#define CHECK_THROWS(expression, error_type)                           \
    do {                                                               \
        bool raised = false;                                           \
        try {                                                          \
            (void)(expression);                                        \
        } catch (const error_type&) {                                  \
            raised = true;                                             \
        }                                                              \
        if (!raised) {                                                 \
            simant_test::fail(__FILE__, __LINE__, #error_type " from " #expression); \
        }                                                              \
    } while (false)
