#include "WaitlistPolicy.h"

const WaitlistPolicy& WaitlistPolicy::get(WaitlistPolicyType type) {
    static const FcfsPolicy fcfs;
    static const PriorityPolicy priority;
    if (type == WaitlistPolicyType::Priority) return priority;
    return fcfs;
}

WaitlistPolicyType FcfsPolicy::getType() const { return WaitlistPolicyType::FirstComeFirstServed; }

std::size_t FcfsPolicy::insertPosition(const std::deque<Registration>& waitlist, const Registration&) const {
    return waitlist.size();  // always the back
}

WaitlistPolicyType PriorityPolicy::getType() const { return WaitlistPolicyType::Priority; }

std::size_t PriorityPolicy::insertPosition(const std::deque<Registration>& waitlist,
                                           const Registration& newcomer) const {
    // Walk back from the end past every student with a LOWER class year. Students with the same
    // class year stay ahead of the newcomer, which breaks ties by join order.
    std::size_t position = waitlist.size();
    while (position > 0 && waitlist[position - 1].getClassYear() < newcomer.getClassYear()) {
        --position;
    }
    return position;
}
