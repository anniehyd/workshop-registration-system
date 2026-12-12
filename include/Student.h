#pragma once
#include <stdexcept>
#include <string>
#include <utility>

#include "Validation.h"

// A student from the students data file. Immutable: the program never edits students.
class Student {
public:
    Student(std::string id, std::string name, int classYear)  // throws std::invalid_argument on a bad class year
        : id_(std::move(id)), name_(std::move(name)), classYear_(classYear) {
        if (!isValidClassYear(classYear_)) {
            throw std::invalid_argument("class year must be between " + std::to_string(kMinClassYear) + " and " +
                                        std::to_string(kMaxClassYear));
        }
    }

    const std::string& getId() const { return id_; }
    const std::string& getName() const { return name_; }
    int getClassYear() const { return classYear_; }  // 1 = first year ... 4 = senior

private:
    std::string id_;
    std::string name_;
    int classYear_;
};
