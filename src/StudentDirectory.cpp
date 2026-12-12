#include "StudentDirectory.h"

bool StudentDirectory::add(const Student& student) {
    return students_.emplace(student.getId(), student).second;
}

const Student* StudentDirectory::find(const std::string& id) const {
    const auto it = students_.find(id);
    return it == students_.end() ? nullptr : &it->second;
}

bool StudentDirectory::contains(const std::string& id) const { return students_.count(id) > 0; }

std::vector<Student> StudentDirectory::all() const {
    std::vector<Student> result;
    result.reserve(students_.size());
    for (const auto& entry : students_) result.push_back(entry.second);  // std::map is sorted by ID
    return result;
}

std::size_t StudentDirectory::size() const { return students_.size(); }
