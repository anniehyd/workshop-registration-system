#pragma once
#include <cstddef>
#include <deque>
#include <string>

#include "Registration.h"
#include "Types.h"

// Strategy pattern: an in-person workshop delegates "where does a new student go in the waitlist?"
// to its policy. The waitlist is kept in promotion order, so the front is always promoted next and a
// student's position is always the number of students ahead of them plus one.
// Policies are stateless, so one shared instance per type is enough (see get()).
class WaitlistPolicy {
public:
    virtual ~WaitlistPolicy() = default;
    virtual WaitlistPolicyType getType() const = 0;
    std::string getName() const { return toString(getType()); }
    // Index (0 = front, waitlist.size() = back) at which `newcomer` is inserted.
    virtual std::size_t insertPosition(const std::deque<Registration>& waitlist,
                                       const Registration& newcomer) const = 0;

    static const WaitlistPolicy& get(WaitlistPolicyType type);
};

// First-Come-First-Served: a newcomer always joins the back; the earliest joiner is promoted first.
class FcfsPolicy : public WaitlistPolicy {
public:
    WaitlistPolicyType getType() const override;
    std::size_t insertPosition(const std::deque<Registration>& waitlist, const Registration& newcomer) const override;
};

// Priority: the student with the highest class year is promoted first; ties keep join order.
class PriorityPolicy : public WaitlistPolicy {
public:
    WaitlistPolicyType getType() const override;
    std::size_t insertPosition(const std::deque<Registration>& waitlist, const Registration& newcomer) const override;
};
