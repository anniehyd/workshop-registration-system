#include "Menu.h"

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
    std::ostream& out = io_.out();
    out << std::left << std::setw(7) << "ID" << std::setw(26) << "Name" << std::setw(11) << "Type" << std::right
        << std::setw(10) << "Capacity" << std::setw(11) << "Seats left" << std::setw(9) << "Waitlist" << "  "
        << std::left << "Policy" << '\n';
    for (const WorkshopSummary& w : workshops) {
        const std::string shownName = w.name.size() > 25 ? w.name.substr(0, 22) + "..." : w.name;
        const bool limited = w.capacity != kNoSeatLimit;
        out << std::left << std::setw(7) << w.id << std::setw(26) << shownName << std::setw(11) << toString(w.type)
            << std::right << std::setw(10) << (limited ? std::to_string(w.capacity) : "unlimited") << std::setw(11)
            << (limited ? std::to_string(w.remainingSeats) : "unlimited") << std::setw(9)
            << (limited ? std::to_string(w.waitlistSize) : "-") << "  " << std::left
            << (limited ? w.policyName : "-") << '\n';
    }
}
