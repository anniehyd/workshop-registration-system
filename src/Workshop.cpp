#include "Workshop.h"

#include <algorithm>
#include <utility>

namespace {

template <typename Container>
auto findStudent(Container& registrations, const std::string& studentId) {
    return std::find_if(registrations.begin(), registrations.end(),
                        [&studentId](const Registration& r) { return r.getStudentId() == studentId; });
}

}  // namespace

Workshop::Workshop(std::string id, std::string name) : id_(std::move(id)), name_(std::move(name)) {}

std::string Workshop::getTypeName() const { return toString(getType()); }

const std::string& Workshop::getId() const { return id_; }

const std::string& Workshop::getName() const { return name_; }

int Workshop::getConfirmedCount() const { return static_cast<int>(confirmed_.size()); }

bool Workshop::hasStudent(const std::string& studentId) const {
    return isConfirmed(studentId) || getWaitlistPosition(studentId) > 0;
}

bool Workshop::isConfirmed(const std::string& studentId) const {
    return findStudent(confirmed_, studentId) != confirmed_.end();
}

const std::vector<Registration>& Workshop::getConfirmed() const { return confirmed_; }

bool Workshop::addConfirmed(const Student& student) {
    if (hasStudent(student.getId()) || isFull()) {
        return false;
    }
    confirmed_.emplace_back(student, id_, RegistrationStatus::Confirmed);
    return true;
}

bool Workshop::removeConfirmed(const std::string& studentId) {
    const auto it = findStudent(confirmed_, studentId);
    if (it == confirmed_.end()) {
        return false;
    }
    confirmed_.erase(it);  // erase keeps the order of the remaining students
    return true;
}

// --- "no waitlist" defaults, overridden by InPersonWorkshop ---

const WaitlistPolicy* Workshop::getPolicy() const { return nullptr; }

const std::deque<Registration>& Workshop::getWaitlist() const {
    static const std::deque<Registration> empty;
    return empty;
}

int Workshop::getWaitlistPosition(const std::string&) const { return 0; }

int Workshop::addToWaitlist(const Student&) { return 0; }

bool Workshop::restoreWaitlisted(const Student&) { return false; }

bool Workshop::removeFromWaitlist(const std::string&) { return false; }

std::string Workshop::promoteFromWaitlist() { return ""; }
