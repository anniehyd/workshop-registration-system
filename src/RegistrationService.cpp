// STUB - to be replaced by B
#include "RegistrationService.h"

RegistrationService::RegistrationService(Storage& storage) : storage_(storage) {}

CreateOutcome RegistrationService::createWorkshop(const std::string&, const std::string&, int) {
    return CreateOutcome::InvalidInput;
}
std::vector<WorkshopSummary> RegistrationService::listWorkshops() const { return {}; }
RegisterResult RegistrationService::registerStudent(const std::string&, const std::string&) { return {}; }
CancelResult RegistrationService::cancel(const std::string&, const std::string&) { return {}; }
StatusResult RegistrationService::getStatus(const std::string&, const std::string&) const { return {}; }
RosterView RegistrationService::getRoster(const std::string&) const { return {}; }
std::vector<Workshop> RegistrationService::snapshotWith(const Workshop&) const { return {}; }
