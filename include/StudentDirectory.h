#pragma once
#include <cstddef>
#include <map>
#include <string>
#include <vector>

#include "Student.h"

// The known students, loaded once at start-up. Lookup by ID is used to reject unknown student IDs
// and to find a student's class year for the Priority waitlist policy.
class StudentDirectory {
public:
    bool add(const Student& student);                   // false if a student with the same ID exists
    const Student* find(const std::string& id) const;   // nullptr if unknown
    bool contains(const std::string& id) const;
    std::vector<Student> all() const;                   // sorted by ID
    std::size_t size() const;

private:
    std::map<std::string, Student> students_;  // key = student ID
};
