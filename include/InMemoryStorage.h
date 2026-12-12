#pragma once
#include <utility>
#include <vector>

#include "Storage.h"

// Test double: keeps data in memory and can simulate a save failure.
class InMemoryStorage : public Storage {
public:
    std::vector<Student> loadStudents() override { return students_; }

    WorkshopList loadWorkshops(const StudentDirectory&) override { return cloneAll(data_); }

    void saveWorkshops(const WorkshopList& workshops) override {
        if (failNextSave_) {
            failNextSave_ = false;
            throw StorageError("simulated save failure");
        }
        data_ = cloneAll(workshops);
        ++saveCount_;
    }

    void setStudents(std::vector<Student> students) { students_ = std::move(students); }
    void addStudent(const Student& student) { students_.push_back(student); }
    void setInitialData(WorkshopList workshops) { data_ = std::move(workshops); }
    void failNextSave() { failNextSave_ = true; }
    int saveCount() const { return saveCount_; }
    const WorkshopList& savedData() const { return data_; }

private:
    std::vector<Student> students_;
    WorkshopList data_;
    bool failNextSave_ = false;
    int saveCount_ = 0;
};
