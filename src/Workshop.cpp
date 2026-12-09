// STUB - to be replaced by B
#include "Workshop.h"

#include <utility>

Workshop::Workshop(std::string id, std::string name, int capacity)
    : id_(std::move(id)), name_(std::move(name)), capacity_(capacity) {}

const std::string& Workshop::getId() const { return id_; }
const std::string& Workshop::getName() const { return name_; }
int Workshop::getCapacity() const { return capacity_; }
int Workshop::getConfirmedCount() const { return 0; }
int Workshop::getRemainingSeats() const { return 0; }
bool Workshop::isFull() const { return false; }

bool Workshop::hasStudent(const std::string&) const { return false; }
bool Workshop::isConfirmed(const std::string&) const { return false; }
int Workshop::getWaitlistPosition(const std::string&) const { return 0; }

const std::vector<Registration>& Workshop::getConfirmed() const { return confirmed_; }
const std::deque<Registration>& Workshop::getWaitlist() const { return waitlist_; }

bool Workshop::addConfirmed(const std::string&) { return false; }
int Workshop::addToWaitlist(const std::string&) { return 0; }
bool Workshop::removeConfirmed(const std::string&) { return false; }
bool Workshop::removeFromWaitlist(const std::string&) { return false; }
std::string Workshop::promoteFromWaitlist() { return ""; }
