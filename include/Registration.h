#pragma once
#include <string>
#include "Student.h"
#include "Types.h"

// One active record linking one student to one workshop. It remembers the student's class year
// at the time of joining, which the Priority waitlist policy compares.
class Registration {
public:
    Registration(const Student& student, std::string workshopId, RegistrationStatus status);

    const std::string& getStudentId() const;
    int getClassYear() const;
    const std::string& getWorkshopId() const;
    RegistrationStatus getStatus() const;
    void setStatus(RegistrationStatus status);

private:
    std::string studentId_;
    int classYear_;
    std::string workshopId_;
    RegistrationStatus status_;
};
