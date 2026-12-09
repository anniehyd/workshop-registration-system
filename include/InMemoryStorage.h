#pragma once
#include <utility>
#include <vector>
#include "Storage.h"

// Test double: keeps data in memory and can simulate a save failure.
class InMemoryStorage : public Storage {
public:
    std::vector<Workshop> loadAll() override { return data_; }

    void saveAll(const std::vector<Workshop>& workshops) override {
        if (failNextSave_) {
            failNextSave_ = false;
            throw StorageError("simulated save failure");
        }
        data_ = workshops;
        ++saveCount_;
    }

    void setInitialData(std::vector<Workshop> workshops) { data_ = std::move(workshops); }
    void failNextSave() { failNextSave_ = true; }
    int saveCount() const { return saveCount_; }
    const std::vector<Workshop>& savedData() const { return data_; }

private:
    std::vector<Workshop> data_;
    bool failNextSave_ = false;
    int saveCount_ = 0;
};
