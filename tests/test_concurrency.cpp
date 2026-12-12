#include <filesystem>
#include <fstream>
#include <future>
#include <set>
#include <string>
#include <thread>
#include <vector>

#include "ConcurrencySimulator.h"
#include "FileStorage.h"
#include "InMemoryStorage.h"
#include "TestUtil.h"

static const WaitlistPolicyType FCFS = WaitlistPolicyType::FirstComeFirstServed;

// Students X1..X<count>; class years cycle 1,2,3,4,1,2,... so Priority has something to sort.
static InMemoryStorage storageWithStudents(int count) {
    InMemoryStorage storage;
    for (int i = 1; i <= count; ++i) storage.addStudent(makeStudent("X" + std::to_string(i), (i - 1) % 4 + 1));
    return storage;
}

// 1: more requests than seats, plus duplicate submissions
static void testBasicSimulation() {
    InMemoryStorage storage = storageWithStudents(10);
    RegistrationService service(storage);
    service.createInPersonWorkshop("W02", "Concurrency Demo", 3, FCFS);
    const SimulationReport report = ConcurrencySimulator(service).run("W02", 10, 2);
    CHECK(report.passed());
    CHECK_EQ(report.confirmedCount, 3);
    CHECK_EQ(report.waitlistedCount, 7);
    CHECK_EQ(report.alreadyRegisteredCount, 2);
    CHECK_EQ(report.otherCount, 0);
    const std::vector<std::string> lines = report.toLines();
    CHECK(!lines.empty() && lines.back() == "Result: PASS");
}

// 2: repeat many times to expose rare race conditions
static void testRepeatedSimulations() {
    int passedRuns = 0;
    for (int run = 0; run < 30; ++run) {
        InMemoryStorage storage = storageWithStudents(40);
        RegistrationService service(storage);
        service.createInPersonWorkshop("R" + std::to_string(run), "Repeat", 5, FCFS);
        if (ConcurrencySimulator(service).run("R" + std::to_string(run), 40, 3).passed()) ++passedRuns;
    }
    CHECK_EQ(passedRuns, 30);
}

// 3: enough seats for everyone
static void testEnoughSeats() {
    InMemoryStorage storage = storageWithStudents(40);
    RegistrationService service(storage);
    service.createInPersonWorkshop("BIG", "Big Room", 50, FCFS);
    const SimulationReport report = ConcurrencySimulator(service).run("BIG", 40, 0);
    CHECK(report.passed());
    CHECK_EQ(report.confirmedCount, 40);
    CHECK_EQ(report.waitlistedCount, 0);
}

// 4: priority workshop: the final waitlist is sorted by class year, whatever the thread order was
static void testPriorityWorkshop() {
    InMemoryStorage storage = storageWithStudents(20);
    RegistrationService service(storage);
    service.createInPersonWorkshop("PRI", "Priority Room", 4, WaitlistPolicyType::Priority);
    const SimulationReport report = ConcurrencySimulator(service).run("PRI", 20, 2);
    CHECK(report.passed());
    CHECK_EQ(report.confirmedCount, 4);
    CHECK_EQ(report.waitlistedCount, 16);
    int previous = kMaxClassYear;
    for (const std::string& id : service.getRoster("PRI").waitlist) {
        const int year = service.findStudent(id)->getClassYear();
        CHECK(year <= previous);
        previous = year;
    }
}

// 5: online workshop: everyone is confirmed
static void testOnlineWorkshop() {
    InMemoryStorage storage = storageWithStudents(30);
    RegistrationService service(storage);
    service.createOnlineWorkshop("ONL", "Remote Python");
    const SimulationReport report = ConcurrencySimulator(service).run("ONL", 30, 2);
    CHECK(report.passed());
    CHECK_EQ(report.confirmedCount, 30);
    CHECK_EQ(report.waitlistedCount, 0);
    CHECK_EQ(report.alreadyRegisteredCount, 2);
    CHECK_EQ(report.capacity, kNoSeatLimit);
}

// 6: preconditions
static void testPreconditions() {
    InMemoryStorage storage = storageWithStudents(5);
    RegistrationService service(storage);
    service.createInPersonWorkshop("W01", "Used", 2, FCFS);
    service.registerStudent("X1", "W01");

    const SimulationReport notEmpty = ConcurrencySimulator(service).run("W01", 5, 0);
    CHECK(!notEmpty.passed());
    CHECK(!notEmpty.errors.empty() && notEmpty.errors[0].find("must have no registrations") != std::string::npos);
    const std::vector<std::string> lines = notEmpty.toLines();
    CHECK(!lines.empty() && lines.back() == "Result: FAIL");

    const SimulationReport missing = ConcurrencySimulator(service).run("NOPE", 5, 0);
    CHECK(!missing.passed());
    CHECK(!missing.errors.empty() && missing.errors[0].find("does not exist") != std::string::npos);

    service.createInPersonWorkshop("W02", "Fresh", 2, FCFS);
    const SimulationReport tooMany = ConcurrencySimulator(service).run("W02", 6, 0);
    CHECK(!tooMany.passed());
    CHECK(!tooMany.errors.empty() && tooMany.errors[0].find("Only 5 students") != std::string::npos);
}

// 7: cancellations and registrations at the same time
static void testConcurrentCancelAndRegister() {
    InMemoryStorage storage = storageWithStudents(10);
    storage.addStudent(makeStudent("Y1"));
    storage.addStudent(makeStudent("Y2"));
    RegistrationService service(storage);
    service.createInPersonWorkshop("W01", "Mixed", 3, FCFS);
    for (int i = 1; i <= 10; ++i) service.registerStudent("X" + std::to_string(i), "W01");
    // now: confirmed X1 X2 X3, waitlist X4 ... X10

    std::promise<void> start;
    std::shared_future<void> go = start.get_future().share();
    std::vector<std::thread> threads;
    threads.emplace_back([&] { go.wait(); service.cancel("X1", "W01"); });
    threads.emplace_back([&] { go.wait(); service.cancel("X2", "W01"); });
    threads.emplace_back([&] { go.wait(); service.registerStudent("Y1", "W01"); });
    threads.emplace_back([&] { go.wait(); service.registerStudent("Y2", "W01"); });
    start.set_value();
    for (auto& t : threads) t.join();

    const RosterView roster = service.getRoster("W01");
    CHECK_EQ(roster.confirmed.size(), static_cast<std::size_t>(3));
    CHECK_EQ(roster.waitlist.size(), static_cast<std::size_t>(7));
    const std::set<std::string> confirmed(roster.confirmed.begin(), roster.confirmed.end());
    // Each cancellation promotes the current front of the queue; Y1/Y2 only join the end.
    CHECK(confirmed == (std::set<std::string>{"X3", "X4", "X5"}));
    std::set<std::string> all(roster.confirmed.begin(), roster.confirmed.end());
    all.insert(roster.waitlist.begin(), roster.waitlist.end());
    CHECK_EQ(all.size(), static_cast<std::size_t>(10));
    CHECK(all.count("X1") == 0 && all.count("X2") == 0);
}

// 8: results survive a restart when using the real file storage
static void testSimulationWithFileStorage() {
    namespace fs = std::filesystem;
    const fs::path dir = fs::temp_directory_path() / "wr_test";
    fs::create_directories(dir);
    const std::string path = (dir / "concurrency.txt").string();
    const std::string studentsPath = (dir / "concurrency_students.txt").string();
    fs::remove(path);
    {
        std::ofstream out(studentsPath, std::ios::trunc);
        for (int i = 1; i <= 10; ++i) out << "STUDENT|X" << i << "|Student " << i << "|" << ((i - 1) % 4 + 1) << '\n';
    }

    FileStorage storage(path, studentsPath);
    RegistrationService service(storage);
    service.createInPersonWorkshop("W02", "Concurrency Demo", 3, WaitlistPolicyType::Priority);
    const SimulationReport report = ConcurrencySimulator(service).run("W02", 10, 2);
    CHECK(report.passed());

    FileStorage reloadedStorage(path, studentsPath);
    RegistrationService reloaded(reloadedStorage);
    const RosterView a = service.getRoster("W02");
    const RosterView b = reloaded.getRoster("W02");
    CHECK(a.confirmed == b.confirmed);
    CHECK(a.waitlist == b.waitlist);
}

int main() {
    testBasicSimulation();
    testRepeatedSimulations();
    testEnoughSeats();
    testPriorityWorkshop();
    testOnlineWorkshop();
    testPreconditions();
    testConcurrentCancelAndRegister();
    testSimulationWithFileStorage();
    return testResult("test_concurrency");
}
