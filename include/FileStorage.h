#pragma once
#include <string>

#include "Storage.h"

// Plain-text file storage: one read-only students file and one workshop data file that is rewritten
// after every change. Format: see the comment at the top of FileStorage.cpp.
// Called only while RegistrationService holds its mutex.
class FileStorage : public Storage {
public:
    FileStorage(std::string dataPath, std::string studentsPath);
    std::vector<Student> loadStudents() override;
    WorkshopList loadWorkshops(const StudentDirectory& students) override;
    void saveWorkshops(const WorkshopList& workshops) override;
    const std::string& getDataPath() const;
    const std::string& getStudentsPath() const;

private:
    std::string dataPath_;
    std::string studentsPath_;
};
