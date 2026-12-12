#include "RegistrationService.h"

#include <utility>

#include "InPersonWorkshop.h"
#include "OnlineWorkshop.h"
#include "Validation.h"
#include "WaitlistPolicy.h"

// Locking rules:
//  1. Every public method takes std::lock_guard on mutex_ before touching students_ or workshops_
//     and keeps it until it returns, so check-then-modify-then-save is one indivisible step.
//  2. Public methods never call each other (std::mutex is not recursive).
//  3. Save-then-commit: changes are made on a copy (clone), saved, and only then written back.

RegistrationService::RegistrationService(Storage& storage) : storage_(storage) {
    for (const Student& s : storage_.loadStudents()) {
        if (!students_.add(s)) {
            throw StorageError("Duplicate student ID in stored data: " + s.getId());
        }
    }
    for (auto& w : storage_.loadWorkshops(students_)) {
        const std::string id = w->getId();
        if (!workshops_.emplace(id, std::move(w)).second) {
            throw StorageError("Duplicate workshop ID in stored data: " + id);
        }
    }
}

WorkshopList RegistrationService::snapshotWith(const Workshop& changed) const {
    WorkshopList all;
    all.reserve(workshops_.size() + 1);
    bool replaced = false;
    for (const auto& entry : workshops_) {
        if (entry.first == changed.getId()) {
            all.push_back(changed.clone());
            replaced = true;
        } else {
            all.push_back(entry.second->clone());
        }
    }
    if (!replaced) {
        all.push_back(changed.clone());
    }
    return all;
}

CreateOutcome RegistrationService::addWorkshop(std::unique_ptr<Workshop> workshop) {
    if (workshops_.count(workshop->getId()) > 0) {
        return CreateOutcome::DuplicateId;
    }
    storage_.saveWorkshops(snapshotWith(*workshop));  // may throw: nothing committed
    const std::string id = workshop->getId();
    workshops_.emplace(id, std::move(workshop));  // commit
    return CreateOutcome::Created;
}

CreateOutcome RegistrationService::createInPersonWorkshop(const std::string& workshopId, const std::string& name,
                                                          int capacity, WaitlistPolicyType policy) {
    if (!isValidId(workshopId) || !isValidWorkshopName(name) || !isValidCapacity(capacity)) {
        return CreateOutcome::InvalidInput;
    }
    std::lock_guard<std::mutex> lock(mutex_);
    return addWorkshop(std::make_unique<InPersonWorkshop>(workshopId, name, capacity, policy));
}

CreateOutcome RegistrationService::createOnlineWorkshop(const std::string& workshopId, const std::string& name) {
    if (!isValidId(workshopId) || !isValidWorkshopName(name)) {
        return CreateOutcome::InvalidInput;
    }
    std::lock_guard<std::mutex> lock(mutex_);
    return addWorkshop(std::make_unique<OnlineWorkshop>(workshopId, name));
}

std::vector<WorkshopSummary> RegistrationService::listWorkshops() const {
    std::lock_guard<std::mutex> lock(mutex_);
    std::vector<WorkshopSummary> summaries;
    summaries.reserve(workshops_.size());
    for (const auto& entry : workshops_) {  // std::map is already sorted by ID
        const Workshop& w = *entry.second;
        WorkshopSummary s;
        s.id = w.getId();
        s.name = w.getName();
        s.type = w.getType();
        s.capacity = w.getCapacity();
        s.confirmedCount = w.getConfirmedCount();
        s.remainingSeats = w.getRemainingSeats();
        s.waitlistSize = static_cast<int>(w.getWaitlist().size());
        s.policyName = w.getPolicy() ? w.getPolicy()->getName() : "";
        summaries.push_back(s);
    }
    return summaries;
}

RosterView RegistrationService::getRoster(const std::string& workshopId) const {
    std::lock_guard<std::mutex> lock(mutex_);
    RosterView view;
    const auto it = workshops_.find(workshopId);
    if (it == workshops_.end()) {
        return view;  // found == false
    }
    const Workshop& w = *it->second;
    view.found = true;
    view.id = w.getId();
    view.name = w.getName();
    view.type = w.getType();
    view.capacity = w.getCapacity();
    view.policyName = w.getPolicy() ? w.getPolicy()->getName() : "";
    for (const Registration& r : w.getConfirmed()) {
        view.confirmed.push_back(r.getStudentId());
    }
    for (const Registration& r : w.getWaitlist()) {
        view.waitlist.push_back(r.getStudentId());
    }
    return view;
}

std::vector<Student> RegistrationService::listStudents() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return students_.all();
}

std::optional<Student> RegistrationService::findStudent(const std::string& studentId) const {
    std::lock_guard<std::mutex> lock(mutex_);
    const Student* s = students_.find(studentId);
    if (s == nullptr) return std::nullopt;
    return *s;
}

RegisterResult RegistrationService::registerStudent(const std::string& studentId, const std::string& workshopId) {
    if (!isValidId(studentId) || !isValidId(workshopId)) {
        return {RegisterOutcome::InvalidInput, 0};
    }
    std::lock_guard<std::mutex> lock(mutex_);
    const Student* student = students_.find(studentId);
    if (student == nullptr) {
        return {RegisterOutcome::UnknownStudent, 0};
    }
    auto it = workshops_.find(workshopId);
    if (it == workshops_.end()) {
        return {RegisterOutcome::WorkshopNotFound, 0};
    }
    if (it->second->hasStudent(studentId)) {
        return {RegisterOutcome::AlreadyRegistered, 0};
    }

    std::unique_ptr<Workshop> updated = it->second->clone();  // work on a copy
    RegisterResult result;
    if (!updated->isFull()) {  // an online workshop is never full
        updated->addConfirmed(*student);
        result = {RegisterOutcome::Confirmed, 0};
    } else {
        result = {RegisterOutcome::Waitlisted, updated->addToWaitlist(*student)};  // position chosen by the policy
    }
    storage_.saveWorkshops(snapshotWith(*updated));  // may throw: nothing committed
    it->second = std::move(updated);                 // commit
    return result;
}

CancelResult RegistrationService::cancel(const std::string& studentId, const std::string& workshopId) {
    if (!isValidId(studentId) || !isValidId(workshopId)) {
        return {CancelOutcome::InvalidInput, ""};
    }
    std::lock_guard<std::mutex> lock(mutex_);
    if (!students_.contains(studentId)) {
        return {CancelOutcome::UnknownStudent, ""};
    }
    auto it = workshops_.find(workshopId);
    if (it == workshops_.end()) {
        return {CancelOutcome::WorkshopNotFound, ""};
    }

    std::unique_ptr<Workshop> updated = it->second->clone();
    CancelResult result;
    if (updated->removeConfirmed(studentId)) {
        const std::string promoted = updated->promoteFromWaitlist();  // "" for online workshops
        result = promoted.empty() ? CancelResult{CancelOutcome::CancelledConfirmed, ""}
                                  : CancelResult{CancelOutcome::CancelledConfirmedAndPromoted, promoted};
    } else if (updated->removeFromWaitlist(studentId)) {
        result = {CancelOutcome::CancelledWaitlisted, ""};
    } else {
        return {CancelOutcome::NotRegistered, ""};  // nothing changed, nothing saved
    }
    storage_.saveWorkshops(snapshotWith(*updated));  // cancellation + promotion saved as ONE change
    it->second = std::move(updated);
    return result;
}

StatusResult RegistrationService::getStatus(const std::string& studentId, const std::string& workshopId) const {
    if (!isValidId(studentId) || !isValidId(workshopId)) {
        return {StatusOutcome::InvalidInput, 0};
    }
    std::lock_guard<std::mutex> lock(mutex_);
    if (!students_.contains(studentId)) {
        return {StatusOutcome::UnknownStudent, 0};
    }
    const auto it = workshops_.find(workshopId);
    if (it == workshops_.end()) {
        return {StatusOutcome::WorkshopNotFound, 0};
    }
    const Workshop& w = *it->second;
    if (w.isConfirmed(studentId)) {
        return {StatusOutcome::Confirmed, 0};
    }
    const int position = w.getWaitlistPosition(studentId);
    if (position > 0) {
        return {StatusOutcome::Waitlisted, position};
    }
    return {StatusOutcome::NotRegistered, 0};
}
