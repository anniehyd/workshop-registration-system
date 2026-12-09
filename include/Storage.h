#pragma once
#include <stdexcept>
#include <vector>
#include "Workshop.h"

class StorageError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

// Abstract persistence interface (Dependency Inversion: the service depends on this, not on files).
class Storage {
public:
    virtual ~Storage() = default;
    // Returns all workshops with confirmed lists and waitlists in order.
    // Returns an empty vector when no data exists yet. Throws StorageError on unreadable or corrupt data.
    virtual std::vector<Workshop> loadAll() = 0;
    // Replaces all stored data. Throws StorageError on failure; on failure the previous data stays intact.
    virtual void saveAll(const std::vector<Workshop>& workshops) = 0;
};
