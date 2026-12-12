#pragma once
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <vector>

#include "Storage.h"
#include "StudentDirectory.h"
#include "Types.h"
#include "Workshop.h"

// Thread-safe: every public method holds mutex_ for its whole duration.
// Every change is saved through Storage BEFORE it is applied in memory (save-then-commit),
// so a StorageError leaves the in-memory state unchanged. StorageError propagates to the caller.
class RegistrationService {
public:
    explicit RegistrationService(Storage& storage);  // loads students and workshops; may throw StorageError

    // Workshops
    CreateOutcome createInPersonWorkshop(const std::string& workshopId, const std::string& name, int capacity,
                                         WaitlistPolicyType policy);
    CreateOutcome createOnlineWorkshop(const std::string& workshopId, const std::string& name);
    std::vector<WorkshopSummary> listWorkshops() const;  // sorted by workshop ID
    RosterView getRoster(const std::string& workshopId) const;

    // Students (read-only: they come from the students file)
    std::vector<Student> listStudents() const;  // sorted by student ID
    std::optional<Student> findStudent(const std::string& studentId) const;

    // Registrations. Unknown student IDs are rejected (proposal: "reject invalid student IDs").
    RegisterResult registerStudent(const std::string& studentId, const std::string& workshopId);
    CancelResult cancel(const std::string& studentId, const std::string& workshopId);
    StatusResult getStatus(const std::string& studentId, const std::string& workshopId) const;

private:
    // Caller must hold mutex_. Returns every workshop, with `changed` replacing the one
    // with the same ID, or appended if no such workshop exists yet.
    WorkshopList snapshotWith(const Workshop& changed) const;
    // Caller must hold mutex_. Saves and commits a brand-new workshop.
    CreateOutcome addWorkshop(std::unique_ptr<Workshop> workshop);

    Storage& storage_;
    mutable std::mutex mutex_;
    StudentDirectory students_;
    std::map<std::string, std::unique_ptr<Workshop>> workshops_;  // key = workshop ID
};
