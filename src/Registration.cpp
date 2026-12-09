// STUB - to be replaced by B
#include "Registration.h"

#include <utility>

Registration::Registration(std::string studentId, std::string workshopId, RegistrationStatus status)
    : studentId_(std::move(studentId)), workshopId_(std::move(workshopId)), status_(status) {}

const std::string& Registration::getStudentId() const { return studentId_; }
const std::string& Registration::getWorkshopId() const { return workshopId_; }
RegistrationStatus Registration::getStatus() const { return status_; }
void Registration::setStatus(RegistrationStatus status) { status_ = status; }
