#include "OnlineWorkshop.h"

#include <utility>

OnlineWorkshop::OnlineWorkshop(std::string id, std::string name) : Workshop(std::move(id), std::move(name)) {}

std::unique_ptr<Workshop> OnlineWorkshop::clone() const { return std::make_unique<OnlineWorkshop>(*this); }

WorkshopType OnlineWorkshop::getType() const { return WorkshopType::Online; }

bool OnlineWorkshop::hasSeatLimit() const { return false; }

int OnlineWorkshop::getCapacity() const { return kNoSeatLimit; }

int OnlineWorkshop::getRemainingSeats() const { return kNoSeatLimit; }

bool OnlineWorkshop::isFull() const { return false; }
