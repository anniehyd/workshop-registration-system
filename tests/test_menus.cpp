#include <sstream>
#include <string>

#include "AdminMenu.h"
#include "InMemoryStorage.h"
#include "MainMenu.h"
#include "StudentMenu.h"
#include "TestUtil.h"

// Students known to every harness: S1..S9 with class years 1..4 cycling (S1 = 1, S2 = 2, S3 = 3, S4 = 4, S5 = 1 ...)
static InMemoryStorage storageWithStudents() {
    InMemoryStorage storage;
    for (int i = 1; i <= 9; ++i) storage.addStudent(Student("S" + std::to_string(i), "Student " + std::to_string(i), (i - 1) % 4 + 1));
    return storage;
}

// A full application wired to in-memory storage, scripted input and captured output.
struct Harness {
    InMemoryStorage storage = storageWithStudents();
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
    for (std::size_t pos = haystack.find(needle); pos != std::string::npos; pos = haystack.find(needle, pos + 1)) {
        ++count;
    }
    return count;
}

// Admin: create W01 (in-person, capacity 2, FCFS), back
static const std::string kCreateW01 = "2\n1\nW01\nIntro to Git\n1\n2\n1\n0\n";

// 1-5: ConsoleIO
static void testReadLineTrims() {
    std::istringstream in("  hello  \n");
    std::ostringstream out;
    ConsoleIO io(in, out);
    CHECK_EQ(io.readLine("> "), std::string("hello"));
}

static void testReadIdRejectsInvalid() {
    std::istringstream in("bad id!\nS1001\n");
    std::ostringstream out;
    ConsoleIO io(in, out);
    CHECK_EQ(io.readId("ID: "), std::string("S1001"));
    CHECK(out.str().find("IDs must be 1-20 characters using letters, digits, '-' or '_'.") != std::string::npos);
}

static void testReadIntInRange() {
    std::istringstream in("abc\n0\n12x\n 3 \n");
    std::ostringstream out;
    ConsoleIO io(in, out);
    CHECK_EQ(io.readIntInRange("N: ", 1, 5), 3);
    CHECK_EQ(countOccurrences(out.str(), "Please enter a whole number from 1 to 5."), 3);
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

static void testReadWorkshopName() {
    std::istringstream in("a|b\nIntro to Git\n");
    std::ostringstream out;
    ConsoleIO io(in, out);
    CHECK_EQ(io.readWorkshopName("Name: "), std::string("Intro to Git"));
    CHECK(out.str().find("Workshop names must be 1-50 characters and cannot contain '|'.") != std::string::npos);
}

// 6: full flow, messages must appear in order
static void testFullFlow() {
    const std::string script =
        "2\n1\nW01\nIntro to Git\n1\n0\n2\n1\n0\n"  // Admin: create W01 in-person (capacity 0 rejected, then 2), FCFS, back
        "1\n"                                         // Student menu
        "2\nS1\nW01\n2\nS2\nW01\n2\nS3\nW01\n"
        "2\nS99\nW01\n"  // unknown student
        "3\nS3\nW01\n"   // status of S3
        "4\nS1\nW01\n"   // S1 cancels
        "3\nS3\nW01\n"   // status of S3 again
        "2\nS2\nW01\n"   // S2 registers again
        "0\n0\n";        // back, exit
    Harness h(script);
    h.mainMenu.run();
    const std::string expected[] = {
        "Please enter a whole number from 1 to 1000.",
        "Workshop W01 created: Intro to Git (In-person, capacity 2, First-Come-First-Served waitlist).",
        "Registration confirmed: S1 is registered for W01.",
        "Workshop W01 is full. S3 has been added to the waitlist at position 1.",
        "Student ID S99 is not in the student list.",
        "S3: WAITLISTED in W01 (position 1).",
        "Cancelled: S1's seat in W01 has been given to S3 from the waitlist.",
        "S3: CONFIRMED in W01.",
        "S2 already has an active registration for W01.",
    };
    const std::string output = h.out.str();
    std::size_t from = 0;
    for (const std::string& line : expected) {
        const std::size_t at = output.find(line, from);
        CHECK(at != std::string::npos);
        if (at == std::string::npos) {
            std::cerr << "  missing (in order): " << line << '\n';
        } else {
            from = at + line.size();
        }
    }
}

// 7: browse table
static void testBrowseTable() {
    Harness h(kCreateW01 + "2\n1\nW05\nRemote Python\n2\n0\n1\n1\n0\n0\n");
    h.mainMenu.run();
    CHECK(h.outputHas("Workshop W05 created: Remote Python (Online, no seat limit)."));
    CHECK(h.outputHas("Seats left"));
    CHECK(h.outputHas("Policy"));
    CHECK(h.outputHas("W01"));
    CHECK(h.outputHas("Intro to Git"));
    CHECK(h.outputHas("In-person"));
    CHECK(h.outputHas("First-Come-First-Served"));
    CHECK(h.outputHas("Online"));
    CHECK(h.outputHas("unlimited"));
}

// 8: no workshops
static void testNoWorkshops() {
    Harness h("1\n1\n0\n0\n");
    h.mainMenu.run();
    CHECK(h.outputHas("No workshops available."));
}

// 9: invalid menu choice
static void testInvalidMenuChoice() {
    Harness h("9\n0\n");
    h.mainMenu.run();
    CHECK(h.outputHas("Please enter a whole number from 0 to 2."));
}

// 10: save failure
static void testSaveFailure() {
    Harness h(kCreateW01 + "0\n");
    h.storage.failNextSave();
    h.mainMenu.run();
    CHECK(h.outputHas("Error: could not save data (simulated save failure). The operation was not applied."));
    CHECK(h.service.listWorkshops().empty());
}

// 11: roster, with names and class years, under the Priority policy
static void testRoster() {
    Harness h("2\n1\nW01\nResume Clinic\n1\n1\n2\n0\n"            // Admin: W01 in-person, capacity 1, Priority
              "1\n2\nS1\nW01\n2\nS2\nW01\n2\nS4\nW01\n0\n"        // S1 (year 1) confirmed; S2 (2), S4 (4) waitlisted
              "2\n3\nW01\n0\n0\n");                               // Admin: roster
    h.mainMenu.run();
    CHECK(h.outputHas("Workshop W01 created: Resume Clinic (In-person, capacity 1, Priority waitlist)."));
    CHECK(h.outputHas("Workshop W01 is full. S4 has been added to the waitlist at position 1."));
    CHECK(h.outputHas("Workshop W01 - Resume Clinic (In-person, capacity 1, Priority waitlist)"));
    CHECK(h.outputHas("Confirmed (1/1):"));
    CHECK(h.outputHas("  1. S1 (Student 1, year 1)"));
    CHECK(h.outputHas("Waitlist (2):"));
    CHECK(h.outputHas("  1. S4 (Student 4, year 4)"));
    CHECK(h.outputHas("  2. S2 (Student 2, year 2)"));
}

// 12: online roster has no waitlist section
static void testOnlineRoster() {
    Harness h("2\n1\nW05\nRemote Python\n2\n0\n"
              "1\n2\nS1\nW05\n2\nS2\nW05\n0\n"
              "2\n3\nW05\n0\n0\n");
    h.mainMenu.run();
    CHECK(h.outputHas("Workshop W05 - Remote Python (Online, no seat limit)"));
    CHECK(h.outputHas("Confirmed (2):"));
    CHECK(!h.outputHas("Waitlist ("));
}

// 13: student list
static void testViewStudents() {
    Harness h("2\n4\n0\n0\n");
    h.mainMenu.run();
    CHECK(h.outputHas("Students (9):"));
    CHECK(h.outputHas("  S4  Student 4  (year 4)"));
}

// 14: EOF inside a menu
static void testEofInMenu() {
    Harness h("1\n");
    bool threw = false;
    try {
        h.mainMenu.run();
    } catch (const InputClosed&) {
        threw = true;
    }
    CHECK(threw);
}

// 15: duplicate workshop
static void testDuplicateCreate() {
    Harness h("2\n1\nW01\nIntro to Git\n1\n2\n1\n1\nW01\nOther\n2\n0\n0\n");
    h.mainMenu.run();
    CHECK(h.outputHas("A workshop with ID W01 already exists."));
}

// 16: workshop not found
static void testWorkshopNotFound() {
    Harness h(kCreateW01 + "1\n2\nS1\nW99\n0\n0\n");
    h.mainMenu.run();
    CHECK(h.outputHas("Workshop W99 does not exist."));
}

// 17: simulation from the admin menu
static void testSimulationFromMenu() {
    Harness h("2\n1\nW02\nConcurrency Demo\n1\n3\n1\n5\nW02\n9\n0\n0\n");
    h.mainMenu.run();
    CHECK(h.outputHas("Number of distinct students (2-9): "));
    CHECK(h.outputHas("Confirmed: 3 | Waitlisted: 6 | Already registered: 2 | Other: 0"));
    CHECK(h.outputHas("Result: PASS"));
}

int main() {
    testReadLineTrims();
    testReadIdRejectsInvalid();
    testReadIntInRange();
    testEofThrows();
    testReadWorkshopName();
    testFullFlow();
    testBrowseTable();
    testNoWorkshops();
    testInvalidMenuChoice();
    testSaveFailure();
    testRoster();
    testOnlineRoster();
    testViewStudents();
    testEofInMenu();
    testDuplicateCreate();
    testWorkshopNotFound();
    testSimulationFromMenu();
    return testResult("test_menus");
}
