#include "FileStorage.h"

#include <cctype>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <functional>
#include <string>
#include <unordered_map>
#include <utility>

#include "InPersonWorkshop.h"
#include "OnlineWorkshop.h"
#include "Validation.h"

// Students file (read only, one record per line, fields separated by '|'):
//   # Campus Workshop Registration students v1
//   STUDENT|<id>|<name>|<class year 1-4>
//
// Workshop data file (rewritten after every change):
//   # Campus Workshop Registration data v2
//   WORKSHOP|<id>|<name>|IN_PERSON|<capacity>|<FCFS or PRIORITY>
//   WORKSHOP|<id>|<name>|ONLINE
//   CONFIRMED|<workshop id>|<student id>   (registration order)
//   WAITLIST|<workshop id>|<student id>    (promotion order, front first; in-person workshops only)
// Each workshop's CONFIRMED lines come before its WAITLIST lines. Every student ID must exist in the
// students file. The v1 line "WORKSHOP|<id>|<name>|<capacity>" is still accepted as an in-person
// First-Come-First-Served workshop.

namespace {

const char* const kDataHeader = "# Campus Workshop Registration data v2";
const char* const kInPersonTag = "IN_PERSON";
const char* const kOnlineTag = "ONLINE";
const char* const kFcfsTag = "FCFS";
const char* const kPriorityTag = "PRIORITY";

std::vector<std::string> split(const std::string& line, char separator) {
    std::vector<std::string> fields;
    std::string current;
    for (char c : line) {
        if (c == separator) {
            fields.push_back(current);
            current.clear();
        } else {
            current += c;
        }
    }
    fields.push_back(current);  // keeps empty trailing fields
    return fields;
}

// 1-4 plain digits, no sign.
bool parseSmallNumber(const std::string& text, int& value) {
    if (text.empty() || text.size() > 4) return false;
    for (unsigned char c : text) {
        if (!std::isdigit(c)) return false;
    }
    value = std::stoi(text);
    return true;
}

bool parsePolicy(const std::string& text, WaitlistPolicyType& policy) {
    if (text == kFcfsTag) {
        policy = WaitlistPolicyType::FirstComeFirstServed;
        return true;
    }
    if (text == kPriorityTag) {
        policy = WaitlistPolicyType::Priority;
        return true;
    }
    return false;
}

const char* policyTag(WaitlistPolicyType policy) {
    return policy == WaitlistPolicyType::Priority ? kPriorityTag : kFcfsTag;
}

// Reads a file line by line, skipping blank lines and '#' comments, tolerating CRLF.
// `onRecord(fields, lineNo)` is called for every data line.
void readRecords(const std::string& path, const std::function<void(const std::vector<std::string>&, int)>& onRecord) {
    std::ifstream in(path);
    if (!in) {
        throw StorageError("Cannot open file: " + path);
    }
    std::string line;
    int lineNo = 0;
    while (std::getline(in, line)) {
        ++lineNo;
        if (!line.empty() && line.back() == '\r') line.pop_back();  // tolerate Windows line endings
        const std::string trimmed = trim(line);
        if (trimmed.empty() || trimmed[0] == '#') continue;
        onRecord(split(line, '|'), lineNo);
    }
    if (in.bad()) {
        throw StorageError("Error while reading " + path);
    }
}

// Writes `content` to path + ".tmp" and then renames it over `path` in one step.
void writeAtomically(const std::string& path, const std::string& content) {
    const std::string tmpPath = path + ".tmp";
    {
        std::ofstream out(tmpPath, std::ios::trunc);
        if (!out) throw StorageError("Cannot write temporary file: " + tmpPath);
        out << content;
        out.flush();
        if (!out) {
            out.close();
            std::remove(tmpPath.c_str());
            throw StorageError("Failed while writing: " + tmpPath);
        }
    }
    std::error_code ec;
    std::filesystem::rename(tmpPath, path, ec);  // replaces the old file in one step
    if (ec) {
        std::remove(tmpPath.c_str());
        throw StorageError("Cannot replace data file " + path + ": " + ec.message());
    }
}

}  // namespace

FileStorage::FileStorage(std::string dataPath, std::string studentsPath)
    : dataPath_(std::move(dataPath)), studentsPath_(std::move(studentsPath)) {}

const std::string& FileStorage::getDataPath() const { return dataPath_; }

const std::string& FileStorage::getStudentsPath() const { return studentsPath_; }

std::vector<Student> FileStorage::loadStudents() {
    std::error_code ec;
    if (!std::filesystem::exists(studentsPath_, ec)) {
        throw StorageError("Students file not found: " + studentsPath_);
    }
    std::vector<Student> students;
    std::unordered_map<std::string, bool> seen;
    readRecords(studentsPath_, [&](const std::vector<std::string>& fields, int lineNo) {
        auto error = [&](const std::string& reason) {
            return StorageError(studentsPath_ + " line " + std::to_string(lineNo) + ": " + reason);
        };
        if (fields[0] != "STUDENT") throw error("unknown record type '" + fields[0] + "'");
        if (fields.size() != 4) throw error("STUDENT needs 4 fields");
        if (!isValidId(fields[1])) throw error("invalid student ID '" + fields[1] + "'");
        if (!isValidStudentName(fields[2])) throw error("invalid student name");
        int classYear = 0;
        if (!parseSmallNumber(fields[3], classYear) || !isValidClassYear(classYear)) {
            throw error("invalid class year '" + fields[3] + "'");
        }
        if (seen.count(fields[1]) > 0) throw error("duplicate student ID " + fields[1]);
        seen[fields[1]] = true;
        students.emplace_back(fields[1], fields[2], classYear);
    });
    return students;
}

WorkshopList FileStorage::loadWorkshops(const StudentDirectory& students) {
    std::error_code ec;
    if (!std::filesystem::exists(dataPath_, ec)) {
        return {};  // first run: no data yet
    }
    WorkshopList workshops;
    std::unordered_map<std::string, std::size_t> indexById;

    readRecords(dataPath_, [&](const std::vector<std::string>& fields, int lineNo) {
        auto error = [&](const std::string& reason) {
            return StorageError(dataPath_ + " line " + std::to_string(lineNo) + ": " + reason);
        };
        const std::string& tag = fields[0];

        if (tag == "WORKSHOP") {
            if (fields.size() < 4) throw error("WORKSHOP needs at least 4 fields");
            const std::string& id = fields[1];
            const std::string& name = fields[2];
            const std::string& type = fields[3];
            if (!isValidId(id)) throw error("invalid workshop ID '" + id + "'");
            if (!isValidWorkshopName(name)) throw error("invalid workshop name");
            if (indexById.count(id) > 0) throw error("duplicate workshop ID " + id);

            std::unique_ptr<Workshop> workshop;
            int capacity = 0;
            if (type == kOnlineTag) {
                if (fields.size() != 4) throw error("ONLINE workshop needs 4 fields");
                workshop = std::make_unique<OnlineWorkshop>(id, name);
            } else if (type == kInPersonTag) {
                if (fields.size() != 6) throw error("IN_PERSON workshop needs 6 fields");
                WaitlistPolicyType policy = WaitlistPolicyType::FirstComeFirstServed;
                if (!parseSmallNumber(fields[4], capacity) || !isValidCapacity(capacity)) {
                    throw error("invalid capacity '" + fields[4] + "'");
                }
                if (!parsePolicy(fields[5], policy)) throw error("invalid waitlist policy '" + fields[5] + "'");
                workshop = std::make_unique<InPersonWorkshop>(id, name, capacity, policy);
            } else if (fields.size() == 4 && parseSmallNumber(type, capacity) && isValidCapacity(capacity)) {
                workshop = std::make_unique<InPersonWorkshop>(id, name, capacity);  // v1 line
            } else {
                throw error("invalid workshop type or capacity '" + type + "'");
            }
            indexById[id] = workshops.size();
            workshops.push_back(std::move(workshop));
        } else if (tag == "CONFIRMED" || tag == "WAITLIST") {
            if (fields.size() != 3) throw error(tag + " needs 3 fields");
            const auto found = indexById.find(fields[1]);
            if (found == indexById.end()) throw error("unknown workshop " + fields[1]);
            if (!isValidId(fields[2])) throw error("invalid student ID '" + fields[2] + "'");
            const Student* student = students.find(fields[2]);
            if (student == nullptr) throw error("unknown student " + fields[2] + " (not in the students file)");
            Workshop& workshop = *workshops[found->second];
            if (tag == "CONFIRMED") {
                if (!workshop.getWaitlist().empty()) throw error("CONFIRMED record after WAITLIST records");
                if (!workshop.addConfirmed(*student)) {
                    throw error("duplicate student " + fields[2] + " or capacity exceeded");
                }
            } else if (!workshop.hasSeatLimit()) {
                throw error("online workshop " + fields[1] + " cannot have a waitlist");
            } else if (!workshop.restoreWaitlisted(*student)) {
                throw error("duplicate student " + fields[2]);
            }
        } else {
            throw error("unknown record type '" + tag + "'");
        }
    });

    // Invariant: a workshop with a waitlist must be full.
    for (const auto& w : workshops) {
        if (!w->getWaitlist().empty() && !w->isFull()) {
            throw StorageError(dataPath_ + ": workshop " + w->getId() + " has a waitlist but free seats");
        }
    }
    return workshops;
}

void FileStorage::saveWorkshops(const WorkshopList& workshops) {
    std::string content = std::string(kDataHeader) + '\n';
    for (const auto& w : workshops) {
        content += "WORKSHOP|" + w->getId() + '|' + w->getName() + '|';
        if (w->hasSeatLimit()) {
            content += std::string(kInPersonTag) + '|' + std::to_string(w->getCapacity()) + '|' +
                       policyTag(w->getPolicy()->getType()) + '\n';
        } else {
            content += std::string(kOnlineTag) + '\n';
        }
        for (const Registration& r : w->getConfirmed()) content += "CONFIRMED|" + w->getId() + '|' + r.getStudentId() + '\n';
        for (const Registration& r : w->getWaitlist()) content += "WAITLIST|" + w->getId() + '|' + r.getStudentId() + '\n';
    }
    writeAtomically(dataPath_, content);
}

