#pragma once
#include <deque>
#include <string>
#include <vector>
#include "Registration.h"

// Not thread-safe on its own: RegistrationService guards every access with its mutex.
class Workshop {
public:
    Workshop(std::string id, std::string name, int capacity);  // throws std::invalid_argument if capacity < 1

    const std::string& getId() const;
    const std::string& getName() const;
    int getCapacity() const;
    int getConfirmedCount() const;
    int getRemainingSeats() const;
    bool isFull() const;

    bool hasStudent(const std::string& studentId) const;          // confirmed or waitlisted
    bool isConfirmed(const std::string& studentId) const;
    int getWaitlistPosition(const std::string& studentId) const;  // 1-based, 0 if not waitlisted

    const std::vector<Registration>& getConfirmed() const;
    const std::deque<Registration>& getWaitlist() const;

    bool addConfirmed(const std::string& studentId);        // false if full or student already present
    int addToWaitlist(const std::string& studentId);        // new 1-based position, 0 if student already present
    bool removeConfirmed(const std::string& studentId);     // false if not confirmed; keeps order of others
    bool removeFromWaitlist(const std::string& studentId);  // false if not waitlisted; keeps order of others
    std::string promoteFromWaitlist();  // moves waitlist front to confirmed and returns its ID;
                                        // returns "" and changes nothing if waitlist empty or workshop full

private:
    std::string id_;
    std::string name_;
    int capacity_;
    std::vector<Registration> confirmed_;
    std::deque<Registration> waitlist_;
};
