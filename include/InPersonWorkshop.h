#pragma once
#include <deque>
#include <string>

#include "WaitlistPolicy.h"
#include "Workshop.h"

// A workshop with a fixed number of seats. When it is full, students join a waitlist whose order is
// decided by the workshop's WaitlistPolicy (First-Come-First-Served or Priority).
class InPersonWorkshop : public Workshop {
public:
    InPersonWorkshop(std::string id, std::string name, int capacity,
                     WaitlistPolicyType policy = WaitlistPolicyType::FirstComeFirstServed);
    // throws std::invalid_argument if capacity < 1

    std::unique_ptr<Workshop> clone() const override;
    WorkshopType getType() const override;

    bool hasSeatLimit() const override;
    int getCapacity() const override;
    int getRemainingSeats() const override;
    bool isFull() const override;

    const WaitlistPolicy* getPolicy() const override;
    const std::deque<Registration>& getWaitlist() const override;
    int getWaitlistPosition(const std::string& studentId) const override;
    int addToWaitlist(const Student& student) override;       // position chosen by the policy
    bool restoreWaitlisted(const Student& student) override;  // appended as stored, policy not applied
    bool removeFromWaitlist(const std::string& studentId) override;
    std::string promoteFromWaitlist() override;  // "" if the waitlist is empty or the workshop is full

private:
    int capacity_;
    const WaitlistPolicy* policy_;  // shared stateless instance from WaitlistPolicy::get()
    std::deque<Registration> waitlist_;  // kept in promotion order, front first
};
