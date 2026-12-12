#include "Registration.h"

#include <utility>

Registration::Registration(const Student& student, std::string workshopId, RegistrationStatus status)
    : studentId_(student.getId()),
      classYear_(student.getClassYear()),
      workshopId_(std::move(workshopId)),
      status_(status) {}

const std::string& Registration::getStudentId() const { return studentId_; }

int Registration::getClassYear() const { return classYear_; }

const std::string& Registration::getWorkshopId() const { return workshopId_; }

RegistrationStatus Registration::getStatus() const { return status_; }

void Registration::setStatus(RegistrationStatus status) { status_ = status; }
