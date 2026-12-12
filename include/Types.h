#pragma once
#include <string>
#include <vector>

// The two workshop types from the proposal: in-person (fixed capacity, waitlist) and online (no seat limit).
enum class WorkshopType { InPerson, Online };

// The two waitlist policies from the proposal, used by in-person workshops only.
enum class WaitlistPolicyType { FirstComeFirstServed, Priority };

inline std::string toString(WorkshopType type) {
    return type == WorkshopType::InPerson ? "In-person" : "Online";
}

inline std::string toString(WaitlistPolicyType policy) {
    return policy == WaitlistPolicyType::FirstComeFirstServed ? "First-Come-First-Served" : "Priority";
}

// Returned by getCapacity() / getRemainingSeats() of a workshop without a seat limit.
constexpr int kNoSeatLimit = -1;

enum class RegistrationStatus { Confirmed, Waitlisted };

enum class CreateOutcome { Created, DuplicateId, InvalidInput };

enum class RegisterOutcome { Confirmed, Waitlisted, AlreadyRegistered, UnknownStudent, WorkshopNotFound, InvalidInput };
struct RegisterResult {
    RegisterOutcome outcome = RegisterOutcome::InvalidInput;
    int waitlistPosition = 0;  // 1-based when outcome == Waitlisted, otherwise 0
};

enum class CancelOutcome {
    CancelledConfirmed,             // confirmed seat released, waitlist was empty (or the workshop is online)
    CancelledConfirmedAndPromoted,  // confirmed seat released and given to the next waitlisted student
    CancelledWaitlisted,            // waitlist entry removed, others keep their order
    NotRegistered,
    UnknownStudent,
    WorkshopNotFound,
    InvalidInput
};
struct CancelResult {
    CancelOutcome outcome = CancelOutcome::InvalidInput;
    std::string promotedStudentId;  // non-empty only for CancelledConfirmedAndPromoted
};

enum class StatusOutcome { Confirmed, Waitlisted, NotRegistered, UnknownStudent, WorkshopNotFound, InvalidInput };
struct StatusResult {
    StatusOutcome outcome = StatusOutcome::InvalidInput;
    int waitlistPosition = 0;  // 1-based when outcome == Waitlisted, otherwise 0
};

struct WorkshopSummary {
    std::string id;
    std::string name;
    WorkshopType type = WorkshopType::InPerson;
    int capacity = kNoSeatLimit;        // kNoSeatLimit for online workshops
    int confirmedCount = 0;
    int remainingSeats = kNoSeatLimit;  // kNoSeatLimit for online workshops
    int waitlistSize = 0;               // always 0 for online workshops
    std::string policyName;             // empty for online workshops
};

struct RosterView {
    bool found = false;
    std::string id;
    std::string name;
    WorkshopType type = WorkshopType::InPerson;
    int capacity = kNoSeatLimit;         // kNoSeatLimit for online workshops
    std::string policyName;              // empty for online workshops
    std::vector<std::string> confirmed;  // student IDs in registration order
    std::vector<std::string> waitlist;   // student IDs in queue order, front first
};
