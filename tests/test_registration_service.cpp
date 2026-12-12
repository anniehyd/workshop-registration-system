#include <future>
#include <set>
#include <string>
#include <thread>
#include <vector>

#include "InMemoryStorage.h"
#include "InPersonWorkshop.h"
#include "RegistrationService.h"
#include "TestUtil.h"

static const WaitlistPolicyType FCFS = WaitlistPolicyType::FirstComeFirstServed;

static bool sameRoster(const RosterView& a, const RosterView& b) {
    return a.found == b.found && a.id == b.id && a.name == b.name && a.type == b.type && a.capacity == b.capacity &&
           a.policyName == b.policyName && a.confirmed == b.confirmed && a.waitlist == b.waitlist;
}

// S1..S9 (year 1) and A1..A4 (year 1)
static InMemoryStorage storageWithStudents() {
    InMemoryStorage storage;
    storage.setStudents(makeStudents("S", 9));
    for (const Student& s : makeStudents("A", 4)) storage.addStudent(s);
    return storage;
}

static void testMainScenario() {
    InMemoryStorage storage = storageWithStudents();
    RegistrationService service(storage);

    // 1. create
    CHECK(service.createInPersonWorkshop("W01", "Intro to Git", 2, FCFS) == CreateOutcome::Created);
    auto list = service.listWorkshops();
    CHECK_EQ(list.size(), static_cast<std::size_t>(1));
    CHECK_EQ(list[0].id, std::string("W01"));
    CHECK_EQ(list[0].name, std::string("Intro to Git"));
    CHECK(list[0].type == WorkshopType::InPerson);
    CHECK_EQ(list[0].capacity, 2);
    CHECK_EQ(list[0].remainingSeats, 2);
    CHECK_EQ(list[0].policyName, std::string("First-Come-First-Served"));
    CHECK_EQ(storage.saveCount(), 1);

    // 2. duplicate
    CHECK(service.createInPersonWorkshop("W01", "Other", 3, FCFS) == CreateOutcome::DuplicateId);
    CHECK(service.createOnlineWorkshop("W01", "Other") == CreateOutcome::DuplicateId);
    CHECK_EQ(storage.saveCount(), 1);

    // 3. invalid create
    CHECK(service.createInPersonWorkshop("W 1", "Name", 2, FCFS) == CreateOutcome::InvalidInput);
    CHECK(service.createInPersonWorkshop("W02", "a|b", 2, FCFS) == CreateOutcome::InvalidInput);
    CHECK(service.createInPersonWorkshop("W02", "", 2, FCFS) == CreateOutcome::InvalidInput);
    CHECK(service.createInPersonWorkshop("W02", "Name", 0, FCFS) == CreateOutcome::InvalidInput);
    CHECK(service.createInPersonWorkshop("W02", "Name", 1001, FCFS) == CreateOutcome::InvalidInput);
    CHECK(service.createOnlineWorkshop("W 2", "Name") == CreateOutcome::InvalidInput);
    CHECK(service.createOnlineWorkshop("W02", "a|b") == CreateOutcome::InvalidInput);

    // 4-5. not found / invalid input / unknown student
    CHECK(service.registerStudent("S1", "W99").outcome == RegisterOutcome::WorkshopNotFound);
    CHECK(service.registerStudent("", "W01").outcome == RegisterOutcome::InvalidInput);
    CHECK(service.registerStudent("S 1", "W01").outcome == RegisterOutcome::InvalidInput);
    CHECK(service.registerStudent("NOBODY", "W01").outcome == RegisterOutcome::UnknownStudent);
    CHECK(service.cancel("NOBODY", "W01").outcome == CancelOutcome::UnknownStudent);
    CHECK(service.getStatus("NOBODY", "W01").outcome == StatusOutcome::UnknownStudent);
    CHECK_EQ(storage.saveCount(), 1);

    // 6. fill up and waitlist
    CHECK(service.registerStudent("S1", "W01").outcome == RegisterOutcome::Confirmed);
    CHECK(service.registerStudent("S2", "W01").outcome == RegisterOutcome::Confirmed);
    RegisterResult r3 = service.registerStudent("S3", "W01");
    RegisterResult r4 = service.registerStudent("S4", "W01");
    CHECK(r3.outcome == RegisterOutcome::Waitlisted);
    CHECK_EQ(r3.waitlistPosition, 1);
    CHECK(r4.outcome == RegisterOutcome::Waitlisted);
    CHECK_EQ(r4.waitlistPosition, 2);
    list = service.listWorkshops();
    CHECK_EQ(list[0].remainingSeats, 0);
    CHECK_EQ(list[0].waitlistSize, 2);

    // 7. already registered (confirmed and waitlisted)
    const int savesBefore = storage.saveCount();
    CHECK(service.registerStudent("S1", "W01").outcome == RegisterOutcome::AlreadyRegistered);
    CHECK(service.registerStudent("S3", "W01").outcome == RegisterOutcome::AlreadyRegistered);
    CHECK_EQ(storage.saveCount(), savesBefore);

    // 8. status
    CHECK(service.getStatus("S1", "W01").outcome == StatusOutcome::Confirmed);
    StatusResult s3 = service.getStatus("S3", "W01");
    CHECK(s3.outcome == StatusOutcome::Waitlisted);
    CHECK_EQ(s3.waitlistPosition, 1);
    CHECK(service.getStatus("S9", "W01").outcome == StatusOutcome::NotRegistered);

    // 9. cancel confirmed -> promotion
    CancelResult c1 = service.cancel("S1", "W01");
    CHECK(c1.outcome == CancelOutcome::CancelledConfirmedAndPromoted);
    CHECK_EQ(c1.promotedStudentId, std::string("S3"));
    CHECK(service.getStatus("S3", "W01").outcome == StatusOutcome::Confirmed);
    StatusResult s4 = service.getStatus("S4", "W01");
    CHECK(s4.outcome == StatusOutcome::Waitlisted);
    CHECK_EQ(s4.waitlistPosition, 1);

    // 10. cancel waitlisted
    CHECK(service.cancel("S4", "W01").outcome == CancelOutcome::CancelledWaitlisted);
    CHECK(service.getRoster("W01").waitlist.empty());

    // 11. cancel confirmed with empty waitlist
    CHECK(service.cancel("S2", "W01").outcome == CancelOutcome::CancelledConfirmed);
    CHECK_EQ(service.listWorkshops()[0].remainingSeats, 1);

    // 12. nothing to cancel
    const int savesBefore12 = storage.saveCount();
    CHECK(service.cancel("S9", "W01").outcome == CancelOutcome::NotRegistered);
    CHECK(service.cancel("S1", "W99").outcome == CancelOutcome::WorkshopNotFound);
    CHECK_EQ(storage.saveCount(), savesBefore12);

    // 13. save failure on register leaves state unchanged
    storage.failNextSave();
    bool threw = false;
    try {
        service.registerStudent("S5", "W01");
    } catch (const StorageError&) {
        threw = true;
    }
    CHECK(threw);
    CHECK(service.getStatus("S5", "W01").outcome == StatusOutcome::NotRegistered);
    CHECK_EQ(service.listWorkshops()[0].remainingSeats, 1);

    // 14. save failure on cancel leaves state unchanged
    storage.failNextSave();
    threw = false;
    try {
        service.cancel("S3", "W01");
    } catch (const StorageError&) {
        threw = true;
    }
    CHECK(threw);
    CHECK(service.getStatus("S3", "W01").outcome == StatusOutcome::Confirmed);

    // 15. waitlist order after removing the middle entry
    CHECK(service.createInPersonWorkshop("W02", "Small Room", 1, FCFS) == CreateOutcome::Created);
    service.registerStudent("A1", "W02");
    service.registerStudent("A2", "W02");
    service.registerStudent("A3", "W02");
    service.registerStudent("A4", "W02");
    CHECK(service.cancel("A3", "W02").outcome == CancelOutcome::CancelledWaitlisted);
    CHECK_EQ(service.getStatus("A2", "W02").waitlistPosition, 1);
    CHECK_EQ(service.getStatus("A4", "W02").waitlistPosition, 2);

    // 16. a new service over the same storage restores the same state
    RegistrationService restored(storage);
    CHECK(sameRoster(service.getRoster("W01"), restored.getRoster("W01")));
    CHECK(sameRoster(service.getRoster("W02"), restored.getRoster("W02")));
}

static void testStudents() {
    InMemoryStorage storage = storageWithStudents();
    RegistrationService service(storage);
    const std::vector<Student> all = service.listStudents();
    CHECK_EQ(all.size(), static_cast<std::size_t>(13));
    CHECK(!all.empty() && all.front().getId() == "A1");  // sorted by ID
    CHECK(all.size() == 13 && all.back().getId() == "S9");
    const std::optional<Student> s1 = service.findStudent("S1");
    CHECK(s1.has_value() && s1->getName() == "Student S1" && s1->getClassYear() == 1);
    CHECK(!service.findStudent("NOBODY").has_value());
}

static void testDuplicateStudentInStoredData() {
    InMemoryStorage storage;
    storage.setStudents({makeStudent("S1"), makeStudent("S1")});
    bool threw = false;
    try {
        RegistrationService service(storage);
    } catch (const StorageError&) {
        threw = true;
    }
    CHECK(threw);
}

static void testOnlineWorkshop() {
    InMemoryStorage storage = storageWithStudents();
    RegistrationService service(storage);
    CHECK(service.createOnlineWorkshop("W05", "Remote Python") == CreateOutcome::Created);
    const WorkshopSummary summary = service.listWorkshops()[0];
    CHECK(summary.type == WorkshopType::Online);
    CHECK_EQ(summary.capacity, kNoSeatLimit);
    CHECK_EQ(summary.remainingSeats, kNoSeatLimit);
    CHECK_EQ(summary.policyName, std::string(""));

    // Every registration is confirmed immediately; nobody is ever waitlisted.
    for (int i = 1; i <= 9; ++i) {
        CHECK(service.registerStudent("S" + std::to_string(i), "W05").outcome == RegisterOutcome::Confirmed);
    }
    CHECK_EQ(service.listWorkshops()[0].confirmedCount, 9);
    CHECK_EQ(service.listWorkshops()[0].waitlistSize, 0);
    CHECK(service.registerStudent("S1", "W05").outcome == RegisterOutcome::AlreadyRegistered);
    // Cancelling releases the seat; there is nobody to promote.
    CHECK(service.cancel("S1", "W05").outcome == CancelOutcome::CancelledConfirmed);
    CHECK(service.getStatus("S1", "W05").outcome == StatusOutcome::NotRegistered);
    const RosterView roster = service.getRoster("W05");
    CHECK(roster.type == WorkshopType::Online);
    CHECK_EQ(roster.confirmed.size(), static_cast<std::size_t>(8));
    CHECK(roster.waitlist.empty());

    RegistrationService restored(storage);
    CHECK(sameRoster(roster, restored.getRoster("W05")));
}

static void testPriorityWorkshop() {
    InMemoryStorage storage;
    storage.setStudents({makeStudent("FY", 1), makeStudent("SO", 2), makeStudent("JR", 3), makeStudent("SR1", 4),
                         makeStudent("SR2", 4)});
    RegistrationService service(storage);
    CHECK(service.createInPersonWorkshop("W02", "Resume Clinic", 1, WaitlistPolicyType::Priority) ==
          CreateOutcome::Created);
    CHECK_EQ(service.listWorkshops()[0].policyName, std::string("Priority"));

    CHECK(service.registerStudent("FY", "W02").outcome == RegisterOutcome::Confirmed);
    CHECK_EQ(service.registerStudent("SO", "W02").waitlistPosition, 1);
    CHECK_EQ(service.registerStudent("SR1", "W02").waitlistPosition, 1);  // senior jumps ahead of the sophomore
    CHECK_EQ(service.registerStudent("JR", "W02").waitlistPosition, 2);
    CHECK_EQ(service.registerStudent("SR2", "W02").waitlistPosition, 2);  // tie with SR1: after SR1
    CHECK(service.getRoster("W02").waitlist == (std::vector<std::string>{"SR1", "SR2", "JR", "SO"}));
    CHECK_EQ(service.getStatus("SO", "W02").waitlistPosition, 4);

    // The first-year student keeps the seat until they cancel; then the highest class year is promoted.
    CHECK(service.getStatus("FY", "W02").outcome == StatusOutcome::Confirmed);
    const CancelResult c = service.cancel("FY", "W02");
    CHECK(c.outcome == CancelOutcome::CancelledConfirmedAndPromoted);
    CHECK_EQ(c.promotedStudentId, std::string("SR1"));
    CHECK(service.getRoster("W02").waitlist == (std::vector<std::string>{"SR2", "JR", "SO"}));

    // Restarting restores the priority order and keeps applying the policy.
    RegistrationService restored(storage);
    CHECK(restored.getRoster("W02").waitlist == (std::vector<std::string>{"SR2", "JR", "SO"}));
    CHECK_EQ(restored.listWorkshops()[0].policyName, std::string("Priority"));
    CHECK(restored.cancel("SR2", "W02").outcome == CancelOutcome::CancelledWaitlisted);
    CHECK(restored.cancel("SR1", "W02").promotedStudentId == "JR");
}

static void testDuplicateWorkshopInStoredData() {
    InMemoryStorage storage;
    WorkshopList data;
    data.push_back(std::make_unique<InPersonWorkshop>("X1", "First", 1));
    data.push_back(std::make_unique<InPersonWorkshop>("X1", "Second", 2));
    storage.setInitialData(std::move(data));
    bool threw = false;
    try {
        RegistrationService service(storage);
    } catch (const StorageError&) {
        threw = true;
    }
    CHECK(threw);
}

static void testSimpleConcurrency() {
    InMemoryStorage storage;
    storage.setStudents(makeStudents("T", 20));
    RegistrationService service(storage);
    service.createInPersonWorkshop("W03", "Busy", 5, FCFS);

    std::promise<void> start;
    std::shared_future<void> go = start.get_future().share();
    std::vector<RegisterResult> results(20);
    std::vector<std::thread> threads;
    for (int i = 0; i < 20; ++i) {
        threads.emplace_back([&, i] {
            go.wait();
            results[i] = service.registerStudent("T" + std::to_string(i + 1), "W03");
        });
    }
    start.set_value();
    for (auto& t : threads) t.join();

    int confirmed = 0;
    std::set<int> positions;
    for (const auto& r : results) {
        if (r.outcome == RegisterOutcome::Confirmed) ++confirmed;
        if (r.outcome == RegisterOutcome::Waitlisted) positions.insert(r.waitlistPosition);
    }
    CHECK_EQ(confirmed, 5);
    CHECK_EQ(positions.size(), static_cast<std::size_t>(15));
    CHECK(!positions.empty() && *positions.begin() == 1 && *positions.rbegin() == 15);
    RosterView roster = service.getRoster("W03");
    std::set<std::string> unique(roster.confirmed.begin(), roster.confirmed.end());
    unique.insert(roster.waitlist.begin(), roster.waitlist.end());
    CHECK_EQ(unique.size(), static_cast<std::size_t>(20));
}

int main() {
    testMainScenario();
    testStudents();
    testDuplicateStudentInStoredData();
    testOnlineWorkshop();
    testPriorityWorkshop();
    testDuplicateWorkshopInStoredData();
    testSimpleConcurrency();
    return testResult("test_registration_service");
}
