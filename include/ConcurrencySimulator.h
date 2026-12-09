#pragma once
#include <string>
#include <vector>
#include "RegistrationService.h"

struct SimulationReport {
    std::string workshopId;
    int capacity = 0;
    int distinctStudents = 0;
    int duplicateRequests = 0;
    int confirmedCount = 0;
    int waitlistedCount = 0;
    int alreadyRegisteredCount = 0;
    int otherCount = 0;  // any other outcome or an exception in a thread: always a failure
    bool capacityRespected = false;
    bool noDuplicateRecords = false;
    bool resultsMatchRoster = false;
    bool waitlistPositionsUnique = false;
    std::vector<std::string> errors;  // why the simulation could not run, if it could not

    bool passed() const;
    std::vector<std::string> toLines() const;  // human-readable report, one line per element
};

class ConcurrencySimulator {
public:
    explicit ConcurrencySimulator(RegistrationService& service);
    // Registers `distinctStudents` new IDs (<prefix>-001, <prefix>-002, ...) plus `duplicateRequests`
    // extra requests that reuse <prefix>-001, each on its own std::thread, all released at the same moment.
    // The workshop must already exist and have no registrations.
    SimulationReport run(const std::string& workshopId, int distinctStudents, int duplicateRequests,
                         const std::string& idPrefix = "SIM");

private:
    RegistrationService& service_;
};
