#pragma once
#include <iostream>

// Minimal test helpers: no framework needed. Each test file's main() ends with
// `return testResult("<file name>");`
inline int& testFailures() {
    static int failures = 0;
    return failures;
}

#define CHECK(cond)                                                              \
    do {                                                                         \
        if (!(cond)) {                                                           \
            ++testFailures();                                                    \
            std::cerr << __FILE__ << ":" << __LINE__ << ": CHECK failed: " #cond "\n"; \
        }                                                                        \
    } while (0)

#define CHECK_EQ(a, b)                                                           \
    do {                                                                         \
        if (!((a) == (b))) {                                                     \
            ++testFailures();                                                    \
            std::cerr << __FILE__ << ":" << __LINE__ << ": CHECK_EQ failed: " #a " == " #b "\n"; \
        }                                                                        \
    } while (0)

inline int testResult(const char* name) {
    if (testFailures() == 0) {
        std::cout << name << ": all checks passed\n";
        return 0;
    }
    std::cout << name << ": " << testFailures() << " check(s) failed\n";
    return 1;
}
