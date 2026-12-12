#pragma once
#include <memory>
#include <stdexcept>
#include <vector>

#include "Student.h"
#include "StudentDirectory.h"
#include "Workshop.h"

class StorageError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

// Workshops are polymorphic (InPersonWorkshop / OnlineWorkshop), so they are passed around by pointer.
using WorkshopList = std::vector<std::unique_ptr<Workshop>>;

inline WorkshopList cloneAll(const WorkshopList& workshops) {
    WorkshopList copy;
    copy.reserve(workshops.size());
    for (const auto& w : workshops) copy.push_back(w->clone());
    return copy;
}

// Abstract persistence interface (Dependency Inversion: the service depends on this, not on files).
class Storage {
public:
    virtual ~Storage() = default;
    // Returns the known students. Throws StorageError on unreadable or corrupt data.
    virtual std::vector<Student> loadStudents() = 0;
    // Returns all workshops with confirmed lists and waitlists in stored order. Every student ID in a
    // registration must exist in `students`. Returns an empty list when no data exists yet.
    // Throws StorageError on unreadable or corrupt data.
    virtual WorkshopList loadWorkshops(const StudentDirectory& students) = 0;
    // Replaces all stored workshop data. Throws StorageError on failure; on failure the previous data stays intact.
    virtual void saveWorkshops(const WorkshopList& workshops) = 0;
};
