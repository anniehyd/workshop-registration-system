#pragma once
#include <string>

#include "Workshop.h"

// A workshop with no seat limit: it is never full, so every registration is confirmed immediately
// and there is never a waitlist. It inherits the base class's "no waitlist" behaviour unchanged.
class OnlineWorkshop : public Workshop {
public:
    OnlineWorkshop(std::string id, std::string name);

    std::unique_ptr<Workshop> clone() const override;
    WorkshopType getType() const override;

    bool hasSeatLimit() const override;      // false
    int getCapacity() const override;        // kNoSeatLimit
    int getRemainingSeats() const override;  // kNoSeatLimit
    bool isFull() const override;            // never
};
