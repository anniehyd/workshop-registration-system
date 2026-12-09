#pragma once
#include <string>
#include <vector>

enum class RegistrationStatus { Confirmed, Waitlisted };

enum class CreateOutcome { Created, DuplicateId, InvalidInput };

enum class RegisterOutcome { Confirmed, Waitlisted, AlreadyRegistered, WorkshopNotFound, InvalidInput };
struct RegisterResult {
    RegisterOutcome outcome = RegisterOutcome::InvalidInput;
    int waitlistPosition = 0;  // 1-based when outcome == Waitlisted, otherwise 0
};

enum class CancelOutcome {
    CancelledConfirmed,             // confirmed seat released, waitlist was empty
    CancelledConfirmedAndPromoted,  // confirmed seat released and given to the first waitlisted student
    CancelledWaitlisted,            // waitlist entry removed, others keep their order
    NotRegistered,
    WorkshopNotFound,
    InvalidInput
};
struct CancelResult {
    CancelOutcome outcome = CancelOutcome::InvalidInput;
    std::string promotedStudentId;  // non-empty only for CancelledConfirmedAndPromoted
};

enum class StatusOutcome { Confirmed, Waitlisted, NotRegistered, WorkshopNotFound, InvalidInput };
struct StatusResult {
    StatusOutcome outcome = StatusOutcome::InvalidInput;
    int waitlistPosition = 0;  // 1-based when outcome == Waitlisted, otherwise 0
};

struct WorkshopSummary {
    std::string id;
    std::string name;
    int capacity = 0;
    int confirmedCount = 0;
    int remainingSeats = 0;
    int waitlistSize = 0;
};

struct RosterView {
    bool found = false;
    std::string id;
    std::string name;
    int capacity = 0;
    std::vector<std::string> confirmed;  // student IDs in registration order
    std::vector<std::string> waitlist;   // student IDs in queue order, front first
};
