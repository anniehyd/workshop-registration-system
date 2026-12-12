#include "ConcurrencySimulator.h"

#include <algorithm>
#include <future>
#include <set>
#include <thread>

bool SimulationReport::passed() const {
    return errors.empty() && otherCount == 0 && capacityRespected && noDuplicateRecords && resultsMatchRoster &&
           waitlistOrderValid;
}

std::vector<std::string> SimulationReport::toLines() const {
    std::vector<std::string> lines;
    if (!errors.empty()) {
        for (const std::string& e : errors) lines.push_back("Simulation could not run: " + e);
        lines.push_back("Result: FAIL");
        return lines;
    }
    auto mark = [](bool ok) { return std::string(ok ? "[PASS] " : "[FAIL] "); };
    const std::string seats = capacity == kNoSeatLimit ? "no seat limit" : "capacity " + std::to_string(capacity);
    lines.push_back("Concurrency simulation on " + workshopId + " (" + toString(type) + ", " + seats +
                    (policyName.empty() ? "" : ", " + policyName + " waitlist") + ")");
    lines.push_back("Threads: " + std::to_string(distinctStudents + duplicateRequests) + " (" +
                    std::to_string(distinctStudents) + " distinct students + " + std::to_string(duplicateRequests) +
                    " duplicate requests)");
    lines.push_back("Confirmed: " + std::to_string(confirmedCount) + " | Waitlisted: " + std::to_string(waitlistedCount) +
                    " | Already registered: " + std::to_string(alreadyRegisteredCount) +
                    " | Other: " + std::to_string(otherCount));
    lines.push_back(mark(capacityRespected) + "Capacity respected");
    lines.push_back(mark(noDuplicateRecords) + "No duplicate records");
    lines.push_back(mark(resultsMatchRoster) + "Results match roster");
    lines.push_back(mark(waitlistOrderValid) + "Waitlist order valid");
    lines.push_back(passed() ? "Result: PASS" : "Result: FAIL");
    return lines;
}

ConcurrencySimulator::ConcurrencySimulator(RegistrationService& service) : service_(service) {}

SimulationReport ConcurrencySimulator::run(const std::string& workshopId, int distinctStudents, int duplicateRequests) {
    SimulationReport report;
    report.workshopId = workshopId;
    report.distinctStudents = distinctStudents;
    report.duplicateRequests = duplicateRequests;

    if (distinctStudents < 1 || duplicateRequests < 0 || duplicateRequests > 100) {
        report.errors.push_back("Invalid simulation parameters.");
        return report;
    }
    const std::vector<Student> students = service_.listStudents();
    if (static_cast<int>(students.size()) < distinctStudents) {
        report.errors.push_back("Only " + std::to_string(students.size()) + " students are known; cannot simulate " +
                                std::to_string(distinctStudents) + ".");
        return report;
    }
    const RosterView before = service_.getRoster(workshopId);
    if (!before.found) {
        report.errors.push_back("Workshop " + workshopId + " does not exist.");
        return report;
    }
    if (!before.confirmed.empty() || !before.waitlist.empty()) {
        report.errors.push_back("Workshop " + workshopId + " must have no registrations before a simulation.");
        return report;
    }
    report.type = before.type;
    report.capacity = before.capacity;
    report.policyName = before.policyName;
    const bool limited = before.capacity != kNoSeatLimit;

    // Requests: the first N students, plus duplicates of the first one.
    std::vector<std::string> requests;
    for (int i = 0; i < distinctStudents; ++i) requests.push_back(students[static_cast<std::size_t>(i)].getId());
    const std::string firstId = requests.front();
    for (int i = 0; i < duplicateRequests; ++i) requests.push_back(firstId);

    // One thread per request, all released by the same signal so they really compete.
    std::promise<void> startSignal;
    std::shared_future<void> go = startSignal.get_future().share();
    std::vector<RegisterResult> results(requests.size());
    std::vector<char> threw(requests.size(), 0);  // not vector<bool>: each thread writes its own element
    std::vector<std::thread> threads;
    threads.reserve(requests.size());
    for (std::size_t i = 0; i < requests.size(); ++i) {
        threads.emplace_back([&, i] {
            go.wait();
            try {
                results[i] = service_.registerStudent(requests[i], workshopId);
            } catch (...) {
                threw[i] = 1;
            }
        });
    }
    startSignal.set_value();
    for (std::thread& t : threads) t.join();

    // Count outcomes.
    std::vector<int> positions;
    for (std::size_t i = 0; i < results.size(); ++i) {
        if (threw[i]) {
            ++report.otherCount;
            continue;
        }
        switch (results[i].outcome) {
            case RegisterOutcome::Confirmed: ++report.confirmedCount; break;
            case RegisterOutcome::Waitlisted:
                ++report.waitlistedCount;
                positions.push_back(results[i].waitlistPosition);
                break;
            case RegisterOutcome::AlreadyRegistered: ++report.alreadyRegisteredCount; break;
            default: ++report.otherCount; break;
        }
    }

    // Check the results against the roster.
    const RosterView after = service_.getRoster(workshopId);
    const int confirmedInRoster = static_cast<int>(after.confirmed.size());
    const int waitlistInRoster = static_cast<int>(after.waitlist.size());

    report.capacityRespected = !limited || confirmedInRoster <= report.capacity;

    std::set<std::string> unique(after.confirmed.begin(), after.confirmed.end());
    unique.insert(after.waitlist.begin(), after.waitlist.end());
    report.noDuplicateRecords = static_cast<int>(unique.size()) == confirmedInRoster + waitlistInRoster &&
                                static_cast<int>(unique.size()) == distinctStudents;

    const int expectedConfirmed = limited ? std::min(distinctStudents, report.capacity) : distinctStudents;
    report.resultsMatchRoster = report.confirmedCount == confirmedInRoster &&
                                report.waitlistedCount == waitlistInRoster &&
                                report.confirmedCount == expectedConfirmed &&
                                report.waitlistedCount == distinctStudents - expectedConfirmed &&
                                report.alreadyRegisteredCount == duplicateRequests;

    if (report.policyName == toString(WaitlistPolicyType::Priority)) {
        // Under Priority a later high-priority student shifts earlier ones back, so the positions
        // handed to threads are not stable; check the final order instead: class years never increase.
        bool ordered = true;
        int previousYear = kMaxClassYear + 1;
        for (const std::string& id : after.waitlist) {
            const std::optional<Student> s = service_.findStudent(id);
            const int year = s ? s->getClassYear() : 0;
            if (year > previousYear) ordered = false;
            previousYear = year;
        }
        report.waitlistOrderValid = ordered;
    } else {
        // FCFS (or online, with an empty waitlist): every waitlisted thread got a distinct position 1..k.
        std::sort(positions.begin(), positions.end());
        bool positionsOk = static_cast<int>(positions.size()) == report.waitlistedCount;
        for (std::size_t i = 0; positionsOk && i < positions.size(); ++i) {
            positionsOk = positions[i] == static_cast<int>(i) + 1;
        }
        report.waitlistOrderValid = positionsOk;
    }
    return report;
}
