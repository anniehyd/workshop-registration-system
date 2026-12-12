#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include "FileStorage.h"
#include "InPersonWorkshop.h"
#include "OnlineWorkshop.h"
#include "RegistrationService.h"
#include "TestUtil.h"

namespace fs = std::filesystem;

static const std::string kStudents =
    "# Campus Workshop Registration students v1\n"
    "STUDENT|S1|Alice Chen|1\n"
    "STUDENT|S2|Ben Osei|2\n"
    "STUDENT|S3|Chloe Park|4\n"
    "STUDENT|S4|Dana Lee|3\n";

// Each test gets its own fresh file under <temp>/wr_test.
static std::string freshPath(const std::string& name) {
    const fs::path dir = fs::temp_directory_path() / "wr_test";
    fs::create_directories(dir);
    const fs::path path = dir / name;
    fs::remove(path);
    fs::remove(path.string() + ".tmp");
    return path.string();
}

static void writeFile(const std::string& path, const std::string& content) {
    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    out << content;
}

static std::vector<std::string> readLines(const std::string& path) {
    std::ifstream in(path);
    std::vector<std::string> lines;
    std::string line;
    while (std::getline(in, line)) lines.push_back(line);
    return lines;
}

// A FileStorage over a fresh data file and the standard 4-student file.
static FileStorage storageFor(const std::string& dataName) {
    const std::string studentsPath = freshPath("students_" + dataName);
    writeFile(studentsPath, kStudents);
    return FileStorage(freshPath(dataName), studentsPath);
}

static StudentDirectory directoryOf(FileStorage& storage) {
    StudentDirectory directory;
    for (const Student& s : storage.loadStudents()) directory.add(s);
    return directory;
}

static WorkshopList sampleData() {
    auto w1 = std::make_unique<InPersonWorkshop>("W01", "Intro to Git", 2, WaitlistPolicyType::Priority);
    w1->addConfirmed(makeStudent("S1", 1));
    w1->addConfirmed(makeStudent("S2", 2));
    w1->addToWaitlist(makeStudent("S4", 3));
    w1->addToWaitlist(makeStudent("S3", 4));  // Priority: S3 (year 4) goes ahead of S4 (year 3)
    auto w2 = std::make_unique<InPersonWorkshop>("W02", "Empty One", 5);
    auto w3 = std::make_unique<OnlineWorkshop>("W03", "Remote Python");
    w3->addConfirmed(makeStudent("S1", 1));
    WorkshopList data;
    data.push_back(std::move(w1));
    data.push_back(std::move(w2));
    data.push_back(std::move(w3));
    return data;
}

template <typename Container>
static std::vector<std::string> ids(const Container& regs) {
    std::vector<std::string> out;
    for (const auto& r : regs) out.push_back(r.getStudentId());
    return out;
}

static bool loadThrows(FileStorage& storage) {
    try {
        storage.loadWorkshops(directoryOf(storage));
    } catch (const StorageError&) {
        return true;
    }
    return false;
}

// 1
static void testMissingDataFile() {
    FileStorage storage = storageFor("missing.txt");
    CHECK(storage.loadWorkshops(directoryOf(storage)).empty());
}

// 2
static void testStudentsFile() {
    FileStorage storage = storageFor("students_ok.txt");
    const std::vector<Student> students = storage.loadStudents();
    CHECK_EQ(students.size(), static_cast<std::size_t>(4));
    if (students.size() == 4) {
        CHECK_EQ(students[2].getId(), std::string("S3"));
        CHECK_EQ(students[2].getName(), std::string("Chloe Park"));
        CHECK_EQ(students[2].getClassYear(), 4);
    }

    bool threw = false;
    try {
        FileStorage(freshPath("x.txt"), freshPath("no_students.txt")).loadStudents();
    } catch (const StorageError&) {
        threw = true;
    }
    CHECK(threw);

    const std::vector<std::string> bad = {
        "STUDENT|S1|Alice\n",            // wrong field count
        "STUDENT|S 1|Alice|1\n",         // bad ID
        "STUDENT|S1||1\n",               // empty name
        "STUDENT|S1|Alice|0\n",          // class year too small
        "STUDENT|S1|Alice|5\n",          // class year too large
        "STUDENT|S1|Alice|x\n",          // class year not a number
        "STUDENT|S1|A|1\nSTUDENT|S1|B|1\n",  // duplicate ID
        "WORKSHOP|W01|Name|ONLINE\n",    // wrong record type
    };
    int index = 0;
    for (const std::string& content : bad) {
        const std::string path = freshPath("badstudents" + std::to_string(index++) + ".txt");
        writeFile(path, content);
        threw = false;
        try {
            FileStorage(freshPath("x.txt"), path).loadStudents();
        } catch (const StorageError&) {
            threw = true;
        }
        CHECK(threw);
        if (!threw) std::cerr << "  not rejected: " << content;
    }
}

// 3 + 4
static void testRoundTripAndContent() {
    FileStorage storage = storageFor("roundtrip.txt");
    storage.saveWorkshops(sampleData());

    const WorkshopList loaded = storage.loadWorkshops(directoryOf(storage));
    CHECK_EQ(loaded.size(), static_cast<std::size_t>(3));
    if (loaded.size() == 3) {
        CHECK_EQ(loaded[0]->getId(), std::string("W01"));
        CHECK_EQ(loaded[0]->getName(), std::string("Intro to Git"));
        CHECK(loaded[0]->getType() == WorkshopType::InPerson);
        CHECK_EQ(loaded[0]->getCapacity(), 2);
        CHECK(loaded[0]->getPolicy()->getType() == WaitlistPolicyType::Priority);
        CHECK(ids(loaded[0]->getConfirmed()) == (std::vector<std::string>{"S1", "S2"}));
        CHECK(ids(loaded[0]->getWaitlist()) == (std::vector<std::string>{"S3", "S4"}));
        // Class years are re-read from the students file, so the policy keeps working after a restart.
        CHECK_EQ(loaded[0]->getWaitlist().front().getClassYear(), 4);
        CHECK_EQ(loaded[1]->getId(), std::string("W02"));
        CHECK_EQ(loaded[1]->getCapacity(), 5);
        CHECK(loaded[1]->getPolicy()->getType() == WaitlistPolicyType::FirstComeFirstServed);
        CHECK(loaded[1]->getConfirmed().empty());
        CHECK(loaded[2]->getType() == WorkshopType::Online);
        CHECK_EQ(loaded[2]->getCapacity(), kNoSeatLimit);
        CHECK(ids(loaded[2]->getConfirmed()) == (std::vector<std::string>{"S1"}));
    }

    const std::vector<std::string> expected = {
        "# Campus Workshop Registration data v2",
        "WORKSHOP|W01|Intro to Git|IN_PERSON|2|PRIORITY",
        "CONFIRMED|W01|S1",
        "CONFIRMED|W01|S2",
        "WAITLIST|W01|S3",
        "WAITLIST|W01|S4",
        "WORKSHOP|W02|Empty One|IN_PERSON|5|FCFS",
        "WORKSHOP|W03|Remote Python|ONLINE",
        "CONFIRMED|W03|S1",
    };
    CHECK(readLines(storage.getDataPath()) == expected);
}

// 5
static void testCommentsBlankLinesCrlfAndV1Format() {
    FileStorage storage = storageFor("crlf.txt");
    writeFile(storage.getDataPath(), "# comment\r\n\r\nWORKSHOP|W01|Intro|1\r\nCONFIRMED|W01|S1\r\nWAITLIST|W01|S2\r\n");
    const WorkshopList loaded = storage.loadWorkshops(directoryOf(storage));
    CHECK_EQ(loaded.size(), static_cast<std::size_t>(1));
    if (!loaded.empty()) {
        CHECK_EQ(loaded[0]->getName(), std::string("Intro"));
        CHECK(loaded[0]->getType() == WorkshopType::InPerson);  // v1 line = in-person, FCFS
        CHECK_EQ(loaded[0]->getCapacity(), 1);
        CHECK(loaded[0]->getPolicy()->getType() == WaitlistPolicyType::FirstComeFirstServed);
        CHECK_EQ(loaded[0]->getWaitlistPosition("S2"), 1);
    }
}

// 6
static void testCorruptFiles() {
    const std::vector<std::string> badContents = {
        "BOGUS|x\n",                                                             // unknown tag
        "WORKSHOP|W01|Name\n",                                                   // too few fields
        "WORKSHOP|W01|Name|abc\n",                                               // not a type or capacity
        "WORKSHOP|W01|Name|0\n",                                                 // v1 capacity 0
        "WORKSHOP|W01|Name|IN_PERSON|2\n",                                       // in-person without policy
        "WORKSHOP|W01|Name|IN_PERSON|0|FCFS\n",                                  // capacity 0
        "WORKSHOP|W01|Name|IN_PERSON|2|RANDOM\n",                                // unknown policy
        "WORKSHOP|W01|Name|ONLINE|5\n",                                          // online with extra field
        "CONFIRMED|W09|S1\n",                                                    // unknown workshop
        "WORKSHOP|W01|A|IN_PERSON|2|FCFS\nCONFIRMED|W01|S9\n",                   // unknown student
        "WORKSHOP|W01|A|IN_PERSON|2|FCFS\nWORKSHOP|W01|B|IN_PERSON|2|FCFS\n",    // duplicate workshop ID
        "WORKSHOP|W01|A|IN_PERSON|2|FCFS\nCONFIRMED|W01|S1\nCONFIRMED|W01|S1\n", // duplicate student
        "WORKSHOP|W01|A|IN_PERSON|1|FCFS\nCONFIRMED|W01|S1\nCONFIRMED|W01|S2\n", // over capacity
        "WORKSHOP|W01|A|IN_PERSON|1|FCFS\nCONFIRMED|W01|S1\nWAITLIST|W01|S2\nCONFIRMED|W01|S3\n",  // CONFIRMED after WAITLIST
        "WORKSHOP|W01|A|IN_PERSON|2|FCFS\nCONFIRMED|W01|S1\nWAITLIST|W01|S2\n",  // waitlist but free seats
        "WORKSHOP|W01|A|ONLINE\nWAITLIST|W01|S1\n",                              // online workshop with a waitlist
    };
    int index = 0;
    for (const std::string& content : badContents) {
        FileStorage storage = storageFor("bad" + std::to_string(index++) + ".txt");
        writeFile(storage.getDataPath(), content);
        const bool threw = loadThrows(storage);
        CHECK(threw);
        if (!threw) std::cerr << "  not rejected: " << content;
    }
}

// 7
static void testErrorHasLineNumber() {
    FileStorage storage = storageFor("lineno.txt");
    writeFile(storage.getDataPath(), "# header\nWORKSHOP|W01|Name|ONLINE\nWORKSHOP|W02|Name|IN_PERSON|abc|FCFS\n");
    std::string message;
    try {
        storage.loadWorkshops(directoryOf(storage));
    } catch (const StorageError& e) {
        message = e.what();
    }
    CHECK(message.find("line 3") != std::string::npos);
}

// 8
static void testNoTempFileLeft() {
    FileStorage storage = storageFor("notmp.txt");
    storage.saveWorkshops(sampleData());
    CHECK(!fs::exists(storage.getDataPath() + ".tmp"));
}

// 9
static void testWriteFailure() {
    const std::string path = (fs::temp_directory_path() / "wr_test" / "no_such_dir" / "data.txt").string();
    bool threw = false;
    try {
        FileStorage(path, freshPath("unused_students.txt")).saveWorkshops(sampleData());
    } catch (const StorageError&) {
        threw = true;
    }
    CHECK(threw);
}

// 10
static void testOverwrite() {
    FileStorage storage = storageFor("overwrite.txt");
    storage.saveWorkshops(sampleData());
    WorkshopList one;
    one.push_back(std::make_unique<OnlineWorkshop>("W09", "Only One"));
    storage.saveWorkshops(one);
    const WorkshopList loaded = storage.loadWorkshops(directoryOf(storage));
    CHECK_EQ(loaded.size(), static_cast<std::size_t>(1));
    if (!loaded.empty()) CHECK_EQ(loaded[0]->getId(), std::string("W09"));
}

// 11
static void testWithService() {
    FileStorage storage = storageFor("service.txt");
    {
        RegistrationService service(storage);
        service.createInPersonWorkshop("W01", "Intro to Git", 2, WaitlistPolicyType::Priority);
        service.registerStudent("S1", "W01");  // year 1, confirmed
        service.registerStudent("S2", "W01");  // year 2, confirmed
        service.registerStudent("S4", "W01");  // year 3, waitlist
        service.registerStudent("S3", "W01");  // year 4, waitlist front
        service.cancel("S1", "W01");           // promotes S3
    }
    RegistrationService restored(storage);
    const RosterView roster = restored.getRoster("W01");
    CHECK(roster.found);
    CHECK(roster.confirmed == (std::vector<std::string>{"S2", "S3"}));
    CHECK(roster.waitlist == (std::vector<std::string>{"S4"}));
    CHECK_EQ(roster.policyName, std::string("Priority"));
}

int main() {
    testMissingDataFile();
    testStudentsFile();
    testRoundTripAndContent();
    testCommentsBlankLinesCrlfAndV1Format();
    testCorruptFiles();
    testErrorHasLineNumber();
    testNoTempFileLeft();
    testWriteFailure();
    testOverwrite();
    testWithService();
    return testResult("test_file_storage");
}
