#include "InPersonWorkshop.h"

#include <algorithm>
#include <stdexcept>
#include <utility>

InPersonWorkshop::InPersonWorkshop(std::string id, std::string name, int capacity, WaitlistPolicyType policy)
    : Workshop(std::move(id), std::move(name)), capacity_(capacity), policy_(&WaitlistPolicy::get(policy)) {
    if (capacity_ < 1) {
        throw std::invalid_argument("capacity must be at least 1");
    }
}

std::unique_ptr<Workshop> InPersonWorkshop::clone() const { return std::make_unique<InPersonWorkshop>(*this); }

WorkshopType InPersonWorkshop::getType() const { return WorkshopType::InPerson; }

bool InPersonWorkshop::hasSeatLimit() const { return true; }

int InPersonWorkshop::getCapacity() const { return capacity_; }

int InPersonWorkshop::getRemainingSeats() const { return capacity_ - getConfirmedCount(); }

bool InPersonWorkshop::isFull() const { return getConfirmedCount() >= capacity_; }

const WaitlistPolicy* InPersonWorkshop::getPolicy() const { return policy_; }

const std::deque<Registration>& InPersonWorkshop::getWaitlist() const { return waitlist_; }

int InPersonWorkshop::getWaitlistPosition(const std::string& studentId) const {
    for (std::size_t i = 0; i < waitlist_.size(); ++i) {
        if (waitlist_[i].getStudentId() == studentId) {
            return static_cast<int>(i) + 1;
        }
    }
    return 0;
}

int InPersonWorkshop::addToWaitlist(const Student& student) {
    if (hasStudent(student.getId())) {
        return 0;
    }
    const Registration entry(student, getId(), RegistrationStatus::Waitlisted);
    const std::size_t index = policy_->insertPosition(waitlist_, entry);
    waitlist_.insert(waitlist_.begin() + static_cast<std::ptrdiff_t>(index), entry);
    return static_cast<int>(index) + 1;
}

bool InPersonWorkshop::restoreWaitlisted(const Student& student) {
    if (hasStudent(student.getId())) {
        return false;
    }
    waitlist_.emplace_back(student, getId(), RegistrationStatus::Waitlisted);
    return true;
}

bool InPersonWorkshop::removeFromWaitlist(const std::string& studentId) {
    const auto it = std::find_if(waitlist_.begin(), waitlist_.end(),
                                 [&studentId](const Registration& r) { return r.getStudentId() == studentId; });
    if (it == waitlist_.end()) {
        return false;
    }
    waitlist_.erase(it);  // erase keeps the order of the remaining students
    return true;
}

std::string InPersonWorkshop::promoteFromWaitlist() {
    if (waitlist_.empty() || isFull()) {
        return "";
    }
    Registration promoted = waitlist_.front();
    waitlist_.pop_front();
    promoted.setStatus(RegistrationStatus::Confirmed);
    confirmed_.push_back(promoted);
    return promoted.getStudentId();
}
