// STUB - to be replaced by C
#include "FileStorage.h"

#include <utility>

FileStorage::FileStorage(std::string dataPath, std::string studentsPath)
    : dataPath_(std::move(dataPath)), studentsPath_(std::move(studentsPath)) {}

std::vector<Student> FileStorage::loadStudents() { return {}; }
WorkshopList FileStorage::loadWorkshops(const StudentDirectory&) { return {}; }
void FileStorage::saveWorkshops(const WorkshopList&) {}
const std::string& FileStorage::getDataPath() const { return dataPath_; }
const std::string& FileStorage::getStudentsPath() const { return studentsPath_; }
