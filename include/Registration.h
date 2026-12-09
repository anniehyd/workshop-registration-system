#pragma once
#include <string>
#include "Types.h"

// One active record linking one student to one workshop.
class Registration {
public:
    Registration(std::string studentId, std::string workshopId, RegistrationStatus status);

    const std::string& getStudentId() const;
    const std::string& getWorkshopId() const;
    RegistrationStatus getStatus() const;
    void setStatus(RegistrationStatus status);

private:
    std::string studentId_;
    std::string workshopId_;
    RegistrationStatus status_;
};
