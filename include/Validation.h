#pragma once
#include <cctype>
#include <string>

constexpr int kMinCapacity = 1;
constexpr int kMaxCapacity = 1000;
constexpr int kMinClassYear = 1;  // first-year student
constexpr int kMaxClassYear = 4;  // senior; a higher class year means higher waitlist priority
constexpr std::size_t kMaxIdLength = 20;
constexpr std::size_t kMaxNameLength = 50;

// Removes leading and trailing spaces, tabs, CR and LF.
inline std::string trim(const std::string& s) {
    const char* ws = " \t\r\n";
    const auto begin = s.find_first_not_of(ws);
    if (begin == std::string::npos) return "";
    const auto end = s.find_last_not_of(ws);
    return s.substr(begin, end - begin + 1);
}

// Student and workshop IDs: 1-20 chars, letters, digits, '-' or '_'. Case-sensitive.
inline bool isValidId(const std::string& id) {
    if (id.empty() || id.size() > kMaxIdLength) return false;
    for (unsigned char c : id) {
        if (!(std::isalnum(c) || c == '-' || c == '_')) return false;
    }
    return true;
}

// Workshop and student names: 1-50 chars, no leading/trailing whitespace, no '|', CR or LF.
inline bool isValidName(const std::string& name) {
    if (name.empty() || name.size() > kMaxNameLength) return false;
    if (trim(name) != name) return false;
    for (char c : name) {
        if (c == '|' || c == '\n' || c == '\r') return false;
    }
    return true;
}

inline bool isValidWorkshopName(const std::string& name) { return isValidName(name); }
inline bool isValidStudentName(const std::string& name) { return isValidName(name); }

inline bool isValidCapacity(int capacity) {
    return capacity >= kMinCapacity && capacity <= kMaxCapacity;
}

inline bool isValidClassYear(int classYear) {
    return classYear >= kMinClassYear && classYear <= kMaxClassYear;
}
