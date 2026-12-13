#include "AdminMenu.h"

#include "ConcurrencySimulator.h"
#include "Validation.h"

std::string AdminMenu::title() const { return "Admin Menu"; }

std::vector<std::string> AdminMenu::options() const {
    return {"Create a workshop", "View all workshops", "View workshop roster", "View students",
            "Simulate concurrent registrations"};
}

void AdminMenu::handleChoice(int choice) {
    switch (choice) {
        case 1: createWorkshop(); break;
        case 2: printWorkshopTable(); break;
        case 3: viewRoster(); break;
        case 4: viewStudents(); break;
        case 5: runSimulation(); break;
        default: break;
    }
}

void AdminMenu::createWorkshop() {
    const std::string wid = io_.readId("New workshop ID: ");
    const std::string name = io_.readWorkshopName("Workshop name: ");
    const int type = io_.readIntInRange("Workshop type (1 = In-person, 2 = Online): ", 1, 2);
    CreateOutcome outcome;
    std::string details;
    if (type == 1) {
        const int capacity = io_.readIntInRange("Capacity (1-1000): ", kMinCapacity, kMaxCapacity);
        const int policyChoice = io_.readIntInRange("Waitlist policy (1 = First-Come-First-Served, 2 = Priority): ", 1, 2);
        const WaitlistPolicyType policy = policyChoice == 1 ? WaitlistPolicyType::FirstComeFirstServed
                                                           : WaitlistPolicyType::Priority;
        outcome = service_.createInPersonWorkshop(wid, name, capacity, policy);
        details = "In-person, capacity " + std::to_string(capacity) + ", " + toString(policy) + " waitlist";
    } else {
        outcome = service_.createOnlineWorkshop(wid, name);
        details = "Online, no seat limit";
    }
    switch (outcome) {
        case CreateOutcome::Created:
            io_.print("Workshop " + wid + " created: " + name + " (" + details + ").");
            break;
        case CreateOutcome::DuplicateId:
            io_.print("A workshop with ID " + wid + " already exists.");
            break;
        case CreateOutcome::InvalidInput:
            io_.print("Invalid input.");
            break;
    }
}

void AdminMenu::viewRoster() {
    const std::string wid = io_.readId("Workshop ID: ");
    const RosterView roster = service_.getRoster(wid);
    if (!roster.found) {
        io_.print("Workshop " + wid + " does not exist.");
        return;
    }
    const bool online = roster.type == WorkshopType::Online;
    const std::string details = online ? "Online, no seat limit"
                                      : "In-person, capacity " + std::to_string(roster.capacity) + ", " +
                                            roster.policyName + " waitlist";
    io_.print("Workshop " + roster.id + " - " + roster.name + " (" + details + ")");
    io_.print("Confirmed (" + std::to_string(roster.confirmed.size()) +
              (online ? "" : "/" + std::to_string(roster.capacity)) + "):");
    if (roster.confirmed.empty()) io_.print("  (none)");
    for (std::size_t i = 0; i < roster.confirmed.size(); ++i) {
        io_.print("  " + std::to_string(i + 1) + ". " + describe(roster.confirmed[i]));
    }
    if (online) {
        io_.print("Waitlist: not used for online workshops.");
        return;
    }
    io_.print("Waitlist (" + std::to_string(roster.waitlist.size()) + "):");
    if (roster.waitlist.empty()) io_.print("  (none)");
    for (std::size_t i = 0; i < roster.waitlist.size(); ++i) {
        io_.print("  " + std::to_string(i + 1) + ". " + describe(roster.waitlist[i]));
    }
}

std::string AdminMenu::describe(const std::string& studentId) const {
    const std::optional<Student> student = service_.findStudent(studentId);
    if (!student) return studentId;
    return studentId + " (" + student->getName() + ", year " + std::to_string(student->getClassYear()) + ")";
}

void AdminMenu::viewStudents() {
    const std::vector<Student> students = service_.listStudents();
    io_.print("Students (" + std::to_string(students.size()) + "):");
    if (students.empty()) io_.print("  (none)");
    for (const Student& student : students) {
        io_.print("  " + student.getId() + " (" + student.getName() + ", year " +
                  std::to_string(student.getClassYear()) + ")");
    }
}

void AdminMenu::runSimulation() {
    const int availableStudents = static_cast<int>(service_.listStudents().size());
    if (availableStudents < 2) {
        io_.print("Simulation requires at least 2 students in the student list.");
        return;
    }
    const std::string wid = io_.readId("Workshop ID (must have no registrations): ");
    const int students = io_.readIntInRange(
        "Number of distinct students (2-" + std::to_string(availableStudents) + "): ", 2, availableStudents);
    ConcurrencySimulator simulator(service_);
    const SimulationReport report = simulator.run(wid, students, 2);
    for (const std::string& line : report.toLines()) {
        io_.print(line);
    }
}
