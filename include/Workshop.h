#pragma once
#include <deque>
#include <memory>
#include <string>
#include <vector>

#include "Registration.h"
#include "Student.h"
#include "Types.h"

class WaitlistPolicy;

// Abstract base of the two workshop types (proposal: "share a common Workshop base class").
// Every workshop has an ID, a name and a list of confirmed students. Seat limits and waitlists are
// decided by the subclasses: the base behaves as a workshop WITHOUT a waitlist, and InPersonWorkshop
// overrides the waitlist operations.
// Not thread-safe on its own: RegistrationService guards every access with its mutex.
class Workshop {
public:
    Workshop(std::string id, std::string name);
    virtual ~Workshop() = default;

    virtual std::unique_ptr<Workshop> clone() const = 0;  // polymorphic copy (used for save-then-commit)
    virtual WorkshopType getType() const = 0;
    std::string getTypeName() const;

    // Seats
    virtual bool hasSeatLimit() const = 0;
    virtual int getCapacity() const = 0;        // kNoSeatLimit when !hasSeatLimit()
    virtual int getRemainingSeats() const = 0;  // kNoSeatLimit when !hasSeatLimit()
    virtual bool isFull() const = 0;

    const std::string& getId() const;
    const std::string& getName() const;
    int getConfirmedCount() const;

    bool hasStudent(const std::string& studentId) const;  // confirmed or waitlisted
    bool isConfirmed(const std::string& studentId) const;
    const std::vector<Registration>& getConfirmed() const;

    bool addConfirmed(const Student& student);               // false if full or student already present
    bool removeConfirmed(const std::string& studentId);      // false if not confirmed; keeps order of others

    // Waitlist: only in-person workshops have one. These base versions mean "no waitlist".
    virtual const WaitlistPolicy* getPolicy() const;                     // nullptr: no waitlist
    virtual const std::deque<Registration>& getWaitlist() const;         // always empty
    virtual int getWaitlistPosition(const std::string& studentId) const; // 1-based, 0 if not waitlisted
    virtual int addToWaitlist(const Student& student);                   // new 1-based position, 0 if refused
    virtual bool restoreWaitlisted(const Student& student);              // appends in stored order (loading)
    virtual bool removeFromWaitlist(const std::string& studentId);       // false if not waitlisted
    virtual std::string promoteFromWaitlist();  // moves the waitlist front to confirmed and returns its ID;
                                                // returns "" and changes nothing if nobody can be promoted

protected:
    std::vector<Registration> confirmed_;

private:
    std::string id_;
    std::string name_;
};
