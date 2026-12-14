#include "Menu.h"

#include <algorithm>
#include <iomanip>

Menu::Menu(RegistrationService& service, ConsoleIO& io) : service_(service), io_(io) {}

// Template Method: the loop is fixed here; subclasses decide what is shown and done.
void Menu::run() {
    while (true) {
        io_.print("");
        io_.print("=== " + title() + " ===");
        const std::vector<std::string> opts = options();
        for (std::size_t i = 0; i < opts.size(); ++i) {
            io_.print(std::to_string(i + 1) + ". " + opts[i]);
        }
        io_.print("0. " + backLabel());
        const int choice = io_.readIntInRange("Select an option: ", 0, static_cast<int>(opts.size()));
        if (choice == 0) return;
        try {
            handleChoice(choice);
        } catch (const StorageError& e) {
            io_.print(std::string("Error: could not save data (") + e.what() + "). The operation was not applied.");
        }
    }
}

std::string Menu::backLabel() const { return "Back"; }

void Menu::printWorkshopTable() {
    const std::vector<WorkshopSummary> workshops = service_.listWorkshops();
    if (workshops.empty()) {
        io_.print("No workshops available.");
        return;
    }
    int idWidth = 8;
    for (const WorkshopSummary& w : workshops) {
        idWidth = std::max(idWidth, static_cast<int>(w.id.size()) + 2);
    }
    std::ostream& out = io_.out();
    out << std::left << std::setw(idWidth) << "ID" << std::setw(31) << "Name" << std::setw(12) << "Type"
        << std::right << std::setw(10) << "Capacity" << std::setw(12) << "Seats left" << std::setw(10)
        << "Waitlist" << "  Policy" << '\n';
    for (const WorkshopSummary& w : workshops) {
        const std::string shownName = w.name.size() > 30 ? w.name.substr(0, 27) + "..." : w.name;
        const std::string capacity = w.capacity == kNoSeatLimit ? "Unlimited" : std::to_string(w.capacity);
        const std::string seats = w.remainingSeats == kNoSeatLimit ? "Unlimited" : std::to_string(w.remainingSeats);
        out << std::left << std::setw(idWidth) << w.id << std::setw(31) << shownName << std::setw(12) << toString(w.type)
            << std::right << std::setw(10) << capacity << std::setw(12) << seats << std::setw(10) << w.waitlistSize
            << "  " << (w.policyName.empty() ? "-" : w.policyName) << '\n';
    }
}
