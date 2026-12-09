#pragma once
#include <string>
#include "Storage.h"

// Plain-text file storage. Format: see the C tab. Called only while RegistrationService holds its mutex.
class FileStorage : public Storage {
public:
    explicit FileStorage(std::string filePath);
    std::vector<Workshop> loadAll() override;
    void saveAll(const std::vector<Workshop>& workshops) override;
    const std::string& getFilePath() const;

private:
    std::string filePath_;
};
