#include "StudentMenu.h"

std::string StudentMenu::title() const { return "Student Menu"; }

std::vector<std::string> StudentMenu::options() const {
    return {"Browse workshops", "Register for a workshop", "View my registration status", "Cancel a registration"};
}

void StudentMenu::handleChoice(int choice) {
    switch (choice) {
        case 1: printWorkshopTable(); break;
        case 2: registerForWorkshop(); break;
        case 3: viewStatus(); break;
        case 4: cancelRegistration(); break;
        default: break;
    }
}

namespace {
std::string unknownStudent(const std::string& sid) { return "Student ID " + sid + " is not in the student list."; }
}  // namespace

void StudentMenu::registerForWorkshop() {
    if (service_.listWorkshops().empty()) {
        io_.print("No workshops available.");
        return;
    }
    const std::string sid = io_.readId("Student ID: ");
    const std::string wid = io_.readId("Workshop ID: ");
    const RegisterResult result = service_.registerStudent(sid, wid);
    switch (result.outcome) {
        case RegisterOutcome::Confirmed:
            io_.print("Registration confirmed: " + sid + " is registered for " + wid + ".");
            break;
        case RegisterOutcome::Waitlisted:
            io_.print("Workshop " + wid + " is full. " + sid + " has been added to the waitlist at position " +
                      std::to_string(result.waitlistPosition) + ".");
            break;
        case RegisterOutcome::AlreadyRegistered:
            io_.print(sid + " already has an active registration for " + wid + ".");
            break;
        case RegisterOutcome::UnknownStudent:
            io_.print(unknownStudent(sid));
            break;
        case RegisterOutcome::WorkshopNotFound:
            io_.print("Workshop " + wid + " does not exist.");
            break;
        case RegisterOutcome::InvalidInput:
            io_.print("Invalid input.");
            break;
    }
}

void StudentMenu::viewStatus() {
    const std::string sid = io_.readId("Student ID: ");
    const std::string wid = io_.readId("Workshop ID: ");
    const StatusResult result = service_.getStatus(sid, wid);
    switch (result.outcome) {
        case StatusOutcome::Confirmed:
            io_.print(sid + ": CONFIRMED in " + wid + ".");
            break;
        case StatusOutcome::Waitlisted:
            io_.print(sid + ": WAITLISTED in " + wid + " (position " + std::to_string(result.waitlistPosition) + ").");
            break;
        case StatusOutcome::NotRegistered:
            io_.print(sid + " has no active registration for " + wid + ".");
            break;
        case StatusOutcome::UnknownStudent:
            io_.print(unknownStudent(sid));
            break;
        case StatusOutcome::WorkshopNotFound:
            io_.print("Workshop " + wid + " does not exist.");
            break;
        case StatusOutcome::InvalidInput:
            io_.print("Invalid input.");
            break;
    }
}

void StudentMenu::cancelRegistration() {
    const std::string sid = io_.readId("Student ID: ");
    const std::string wid = io_.readId("Workshop ID: ");
    const CancelResult result = service_.cancel(sid, wid);
    switch (result.outcome) {
        case CancelOutcome::CancelledConfirmed:
            io_.print("Cancelled: " + sid + "'s seat in " + wid + " has been released.");
            break;
        case CancelOutcome::CancelledConfirmedAndPromoted:
            io_.print("Cancelled: " + sid + "'s seat in " + wid + " has been given to " + result.promotedStudentId +
                      " from the waitlist.");
            break;
        case CancelOutcome::CancelledWaitlisted:
            io_.print("Cancelled: " + sid + " has been removed from the waitlist of " + wid + ".");
            break;
        case CancelOutcome::NotRegistered:
            io_.print(sid + " has no active registration for " + wid + ".");
            break;
        case CancelOutcome::UnknownStudent:
            io_.print(unknownStudent(sid));
            break;
        case CancelOutcome::WorkshopNotFound:
            io_.print("Workshop " + wid + " does not exist.");
            break;
        case CancelOutcome::InvalidInput:
            io_.print("Invalid input.");
            break;
    }
}
