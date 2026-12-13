#include <sstream>
#include <string>
#include <vector>

#include "AdminMenu.h"
#include "InMemoryStorage.h"
#include "MainMenu.h"
#include "StudentMenu.h"
#include "TestUtil.h"

static InMemoryStorage menuStorage() {
    InMemoryStorage storage;
    storage.setStudents({Student("S1001", "Alice Chen", 1), Student("S1002", "Ben Osei", 2),
                         Student("S1003", "Chloe Park", 4), Student("S1004", "Dana Lee", 3),
                         Student("S1005", "Eli Novak", 4)});
    return storage;
}

// A full application with preloaded students, scripted input and captured output.
struct Harness {
    InMemoryStorage storage{menuStorage()};
    RegistrationService service{storage};
    std::istringstream in;
    std::ostringstream out;
    ConsoleIO io{in, out};
    StudentMenu student{service, io};
    AdminMenu admin{service, io};
    MainMenu mainMenu{service, io, student, admin};

    explicit Harness(const std::string& input) : in(input) {}
    bool outputHas(const std::string& text) const { return out.str().find(text) != std::string::npos; }
};

static int countOccurrences(const std::string& haystack, const std::string& needle) {
    int count = 0;
    for (std::size_t pos = haystack.find(needle); pos != std::string::npos;
         pos = haystack.find(needle, pos + needle.size())) {
        ++count;
    }
    return count;
}

static void testReadLineTrims() {
    std::istringstream in(" \t hello \t\r\n");
    std::ostringstream out;
    ConsoleIO io(in, out);
    CHECK_EQ(io.readLine("> "), std::string("hello"));
    CHECK_EQ(out.str(), std::string("> "));
}

static void testReadIdRejectsInvalid() {
    std::istringstream in("\nbad id!\n" + std::string(21, 'A') + "\n S1001 \n");
    std::ostringstream out;
    ConsoleIO io(in, out);
    CHECK_EQ(io.readId("ID: "), std::string("S1001"));
    CHECK_EQ(countOccurrences(out.str(), "IDs must be"), 3);
}

static void testReadIntInRange() {
    std::istringstream in("abc\n0\n12x\n999999999999999999999\n-1\n 3 \n");
    std::ostringstream out;
    ConsoleIO io(in, out);
    CHECK_EQ(io.readIntInRange("N: ", 1, 5), 3);
    CHECK_EQ(countOccurrences(out.str(), "Please enter a whole number from 1 to 5."), 5);
}

static void testReadWorkshopName() {
    std::istringstream in("\na|b\n" + std::string(51, 'A') + "\n Intro to Git \n");
    std::ostringstream out;
    ConsoleIO io(in, out);
    CHECK_EQ(io.readWorkshopName("Name: "), std::string("Intro to Git"));
    CHECK_EQ(countOccurrences(out.str(), "Workshop names must be"), 3);
}

static void testEofThrows() {
    std::istringstream in("");
    std::ostringstream out;
    ConsoleIO io(in, out);
    bool threw = false;
    try {
        io.readLine("> ");
    } catch (const InputClosed&) {
        threw = true;
    }
    CHECK(threw);
}

static void testFullFlow() {
    Harness h("2\n1\nW01\nIntro to Git\n1\n0\n2\n1\n0\n"  // In-person, retry capacity, FCFS.
              "1\n"
              "2\nS1001\nW01\n2\nS1002\nW01\n2\nS1003\nW01\n"
              "3\nS1003\nW01\n"
              "4\nS1001\nW01\n"
              "3\nS1003\nW01\n"
              "2\nS1002\nW01\n"
              "0\n0\n");
    h.mainMenu.run();
    const std::string expected[] = {
        "Please enter a whole number from 1 to 1000.",
        "Workshop W01 created:",
        "Registration confirmed: S1001 is registered for W01.",
        "Workshop W01 is full. S1003 has been added to the waitlist at position 1.",
        "S1003: WAITLISTED in W01 (position 1).",
        "Cancelled: S1001's seat in W01 has been given to S1003 from the waitlist.",
        "S1003: CONFIRMED in W01.",
        "S1002 already has an active registration for W01.",
    };
    const std::string output = h.out.str();
    std::size_t from = 0;
    for (const std::string& line : expected) {
        const std::size_t at = output.find(line, from);
        CHECK(at != std::string::npos);
        if (at != std::string::npos) from = at + line.size();
    }
    const RosterView roster = h.service.getRoster("W01");
    CHECK_EQ(roster.confirmed, (std::vector<std::string>{"S1002", "S1003"}));
    CHECK(roster.waitlist.empty());
}

static void testBrowseBothTypes() {
    Harness h("1\n1\n0\n2\n2\n0\n0\n");
    h.service.createInPersonWorkshop("W01", "Intro to Git", 2, WaitlistPolicyType::FirstComeFirstServed);
    h.service.createOnlineWorkshop("W03", "Remote Python");
    h.mainMenu.run();
    CHECK(h.outputHas("Seats left"));
    CHECK(h.outputHas("Intro to Git"));
    CHECK(h.outputHas("Remote Python"));
    CHECK(h.outputHas("In-person"));
    CHECK(h.outputHas("Online"));
    CHECK(h.outputHas("Unlimited"));
    CHECK(!h.outputHas("-1"));
}

static void testNoWorkshops() {
    Harness h("1\n1\n2\n0\n0\n");
    h.mainMenu.run();
    CHECK_EQ(countOccurrences(h.out.str(), "No workshops available."), 2);
    CHECK_EQ(h.storage.saveCount(), 0);
}

static void testInvalidMenuChoice() {
    Harness h("9\n0\n");
    h.mainMenu.run();
    CHECK(h.outputHas("Please enter a whole number from 0 to 2."));
}

static void testCreateSaveFailure() {
    Harness h("2\n1\nW01\nIntro to Git\n1\n2\n1\n2\n0\n0\n");
    h.storage.failNextSave();
    h.mainMenu.run();
    CHECK(h.outputHas("could not save data"));
    CHECK(h.outputHas("The operation was not applied."));
    CHECK(h.outputHas("No workshops available."));  // Menu continues after the error.
    CHECK(!h.outputHas("Workshop W01 created:"));
    CHECK(h.service.listWorkshops().empty());
}

static void testRegistrationSaveFailure() {
    Harness h("1\n2\nS1001\nW01\n3\nS1001\nW01\n0\n0\n");
    h.service.createInPersonWorkshop("W01", "Intro to Git", 1, WaitlistPolicyType::FirstComeFirstServed);
    h.storage.failNextSave();
    h.mainMenu.run();
    CHECK(h.outputHas("The operation was not applied."));
    CHECK(h.outputHas("S1001 has no active registration for W01."));
    CHECK(!h.outputHas("Registration confirmed:"));
    CHECK(h.service.getRoster("W01").confirmed.empty());
}

static void testRosterAndStudentList() {
    Harness h("2\n3\nW02\n4\n0\n0\n");
    h.service.createInPersonWorkshop("W02", "Resume Clinic", 1, WaitlistPolicyType::Priority);
    h.service.registerStudent("S1001", "W02");
    h.service.registerStudent("S1002", "W02");
    h.service.registerStudent("S1003", "W02");
    const int saves = h.storage.saveCount();
    h.mainMenu.run();
    CHECK(h.outputHas("Resume Clinic"));
    CHECK(h.outputHas("Priority"));
    CHECK(h.outputHas("Confirmed (1/1):"));
    CHECK(h.outputHas("Waitlist (2):"));
    CHECK(h.outputHas("1. S1003 (Chloe Park, year 4)"));
    CHECK(h.outputHas("2. S1002 (Ben Osei, year 2)"));
    CHECK(h.outputHas("Students (5):"));
    CHECK(h.outputHas("S1005"));
    CHECK(h.outputHas("Eli Novak"));
    CHECK_EQ(h.storage.saveCount(), saves);
}

static void testEofDuringRegistration() {
    Harness h("1\n2\nS1001\n");  // Input ends before a workshop ID is entered.
    h.service.createOnlineWorkshop("W03", "Remote Python");
    bool threw = false;
    try {
        h.mainMenu.run();
    } catch (const InputClosed&) {
        threw = true;
    }
    CHECK(threw);
    CHECK(h.service.getRoster("W03").confirmed.empty());
}

static void testDuplicateCreate() {
    Harness h("2\n"
              "1\nW01\nIntro to Git\n1\n2\n1\n"
              "1\nW01\nOther\n2\n"
              "0\n0\n");
    h.mainMenu.run();
    CHECK(h.outputHas("A workshop with ID W01 already exists."));
    CHECK_EQ(h.service.listWorkshops().size(), std::size_t(1));
    CHECK_EQ(h.service.getRoster("W01").name, std::string("Intro to Git"));
    CHECK_EQ(h.service.getRoster("W01").type, WorkshopType::InPerson);
    CHECK_EQ(h.storage.saveCount(), 1);
}

static void testUnknownStudents() {
    Harness h("1\n2\nS9999\nW01\n3\nS9999\nW01\n4\nS9999\nW01\n0\n0\n");
    h.service.createOnlineWorkshop("W01", "Remote Python");
    const int saves = h.storage.saveCount();
    h.mainMenu.run();
    CHECK_EQ(countOccurrences(h.out.str(), "Student S9999 is not in the student list."), 3);
    CHECK(h.service.getRoster("W01").confirmed.empty());
    CHECK_EQ(h.storage.saveCount(), saves);
}

static void testWorkshopNotFound() {
    Harness h("1\n2\nS1001\nW99\n3\nS1001\nW99\n4\nS1001\nW99\n0\n"
              "2\n3\nW99\n0\n0\n");
    h.service.createOnlineWorkshop("W01", "Remote Python");
    h.mainMenu.run();
    CHECK_EQ(countOccurrences(h.out.str(), "Workshop W99 does not exist."), 4);
}

static void testNotRegistered() {
    Harness h("1\n3\nS1001\nW01\n4\nS1001\nW01\n0\n0\n");
    h.service.createOnlineWorkshop("W01", "Remote Python");
    const int saves = h.storage.saveCount();
    h.mainMenu.run();
    CHECK_EQ(countOccurrences(h.out.str(), "S1001 has no active registration for W01."), 2);
    CHECK_EQ(h.storage.saveCount(), saves);
}

static void testCancelWaitlistAndLastSeat() {
    Harness h("1\n4\nS1002\nW01\n4\nS1001\nW01\n0\n0\n");
    h.service.createInPersonWorkshop("W01", "Intro to Git", 1, WaitlistPolicyType::FirstComeFirstServed);
    h.service.registerStudent("S1001", "W01");
    h.service.registerStudent("S1002", "W01");
    h.mainMenu.run();
    CHECK(h.outputHas("S1002 has been removed from the waitlist of W01."));
    CHECK(h.outputHas("S1001's seat in W01 has been released."));
    CHECK(h.service.getRoster("W01").confirmed.empty());
    CHECK(h.service.getRoster("W01").waitlist.empty());
}

static void testPrioritySelectedFromMenu() {
    Harness h("2\n1\nW02\nResume Clinic\n1\n1\n2\n0\n"
              "1\n2\nS1001\nW02\n2\nS1002\nW02\n2\nS1003\nW02\n"
              "2\nS1004\nW02\n2\nS1005\nW02\n"
              "3\nS1005\nW02\n4\nS1001\nW02\n0\n0\n");
    h.mainMenu.run();
    CHECK(h.outputHas("S1005: WAITLISTED in W02 (position 2)."));
    CHECK(h.outputHas("has been given to S1003 from the waitlist."));
    const RosterView roster = h.service.getRoster("W02");
    CHECK_EQ(roster.policyName, toString(WaitlistPolicyType::Priority));
    CHECK_EQ(roster.confirmed, (std::vector<std::string>{"S1003"}));
    CHECK_EQ(roster.waitlist, (std::vector<std::string>{"S1005", "S1004", "S1002"}));
}

static void testOnlineSelectedFromMenu() {
    Harness h("2\n1\nW03\nRemote Python\n2\n0\n"  // Online asks for neither capacity nor policy.
              "1\n2\nS1001\nW03\n2\nS1002\nW03\n"
              "4\nS1001\nW03\n3\nS1002\nW03\n0\n"
              "2\n3\nW03\n0\n0\n");
    h.mainMenu.run();
    CHECK(h.outputHas("Registration confirmed: S1002 is registered for W03."));
    CHECK(h.outputHas("S1001's seat in W03 has been released."));
    CHECK(h.outputHas("S1002: CONFIRMED in W03."));
    CHECK(h.outputHas("Online"));
    CHECK(!h.outputHas("-1"));
    const RosterView roster = h.service.getRoster("W03");
    CHECK_EQ(roster.type, WorkshopType::Online);
    CHECK_EQ(roster.confirmed, (std::vector<std::string>{"S1002"}));
    CHECK(roster.waitlist.empty());
}

static void testSimulationFromMenu() {
    Harness h("2\n5\nW04\n6\n5\n5\nW04\n5\n0\n0\n");  // Only five students are loaded; retry six as five.
    h.service.createInPersonWorkshop("W04", "Concurrency Demo", 2, WaitlistPolicyType::FirstComeFirstServed);
    h.mainMenu.run();
    CHECK(h.outputHas("Number of distinct students (2-5):"));
    CHECK(h.outputHas("Please enter a whole number from 2 to 5."));
    CHECK(h.outputHas("Result: PASS"));
    CHECK(h.outputHas("5 distinct students + 2 duplicate requests"));
    CHECK(h.outputHas("Confirmed: 2 | Waitlisted: 3 | Already registered: 2 | Other: 0"));
    CHECK(h.outputHas("must have no registrations before a simulation."));
    const RosterView roster = h.service.getRoster("W04");
    CHECK_EQ(roster.confirmed.size(), std::size_t(2));
    CHECK_EQ(roster.waitlist.size(), std::size_t(3));
}

static void testSimulationNeedsAtLeastTwoStudents() {
    for (int count = 0; count < 2; ++count) {
        InMemoryStorage storage;
        storage.setStudents(makeStudents("S", count));
        RegistrationService service(storage);
        std::istringstream in("5\n0\n");
        std::ostringstream out;
        ConsoleIO io(in, out);
        AdminMenu menu(service, io);
        menu.run();
        CHECK(out.str().find("Simulation requires at least 2 students in the student list.") != std::string::npos);
        CHECK(out.str().find("Workshop ID (must have no registrations):") == std::string::npos);
        CHECK(out.str().find("Number of distinct students") == std::string::npos);
        CHECK_EQ(storage.saveCount(), 0);
    }
}

int main() {
    testReadLineTrims();
    testReadIdRejectsInvalid();
    testReadIntInRange();
    testReadWorkshopName();
    testEofThrows();
    testFullFlow();
    testBrowseBothTypes();
    testNoWorkshops();
    testInvalidMenuChoice();
    testCreateSaveFailure();
    testRegistrationSaveFailure();
    testRosterAndStudentList();
    testEofDuringRegistration();
    testDuplicateCreate();
    testUnknownStudents();
    testWorkshopNotFound();
    testNotRegistered();
    testCancelWaitlistAndLastSeat();
    testPrioritySelectedFromMenu();
    testOnlineSelectedFromMenu();
    testSimulationFromMenu();
    testSimulationNeedsAtLeastTwoStudents();
    return testResult("test_menus");
}
