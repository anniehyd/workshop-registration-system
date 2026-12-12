#pragma once
#include <iostream>
#include <string>
#include <vector>

#include "Student.h"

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

// Test data: a student with a generated name.
inline Student makeStudent(const std::string& id, int classYear = 1) { return Student(id, "Student " + id, classYear); }

// <prefix>1 ... <prefix>N, all with the same class year.
inline std::vector<Student> makeStudents(const std::string& prefix, int count, int classYear = 1) {
    std::vector<Student> students;
    for (int i = 1; i <= count; ++i) students.push_back(makeStudent(prefix + std::to_string(i), classYear));
    return students;
}
