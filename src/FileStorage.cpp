// STUB - to be replaced by C
#include "FileStorage.h"

#include <utility>

FileStorage::FileStorage(std::string filePath) : filePath_(std::move(filePath)) {}

std::vector<Workshop> FileStorage::loadAll() { return {}; }
void FileStorage::saveAll(const std::vector<Workshop>&) {}
const std::string& FileStorage::getFilePath() const { return filePath_; }
