#pragma once
#include <map>
#include <mutex>
#include <string>
#include <vector>
#include "Storage.h"
#include "Types.h"
#include "Workshop.h"

// Thread-safe: every public method holds mutex_ for its whole duration.
// Every change is saved through Storage BEFORE it is applied in memory (save-then-commit),
// so a StorageError leaves the in-memory state unchanged. StorageError propagates to the caller.
class RegistrationService {
public:
    explicit RegistrationService(Storage& storage);  // loads via storage.loadAll(); may throw StorageError

    CreateOutcome createWorkshop(const std::string& workshopId, const std::string& name, int capacity);
    std::vector<WorkshopSummary> listWorkshops() const;  // sorted by workshop ID
    RegisterResult registerStudent(const std::string& studentId, const std::string& workshopId);
    CancelResult cancel(const std::string& studentId, const std::string& workshopId);
    StatusResult getStatus(const std::string& studentId, const std::string& workshopId) const;
    RosterView getRoster(const std::string& workshopId) const;

private:
    // Caller must hold mutex_. Returns every workshop, with `changed` replacing the one
    // with the same ID, or appended if no such workshop exists yet.
    std::vector<Workshop> snapshotWith(const Workshop& changed) const;

    Storage& storage_;
    mutable std::mutex mutex_;
    std::map<std::string, Workshop> workshops_;  // key = workshop ID
};
