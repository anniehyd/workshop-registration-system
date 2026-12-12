#include "ConsoleIO.h"

#include <cctype>

#include "Validation.h"

namespace {

// Accepts only an optional '-' followed by 1-9 digits (9 digits cannot overflow int).
bool parseWholeNumber(const std::string& text, int& value) {
    std::size_t start = (!text.empty() && text[0] == '-') ? 1 : 0;
    const std::size_t digits = text.size() - start;
    if (digits == 0 || digits > 9) {
        return false;
    }
    for (std::size_t i = start; i < text.size(); ++i) {
        if (!std::isdigit(static_cast<unsigned char>(text[i]))) {
            return false;
        }
    }
    value = std::stoi(text);
    return true;
}

}  // namespace

ConsoleIO::ConsoleIO(std::istream& in, std::ostream& out) : in_(in), out_(out) {}

std::string ConsoleIO::readLine(const std::string& prompt) {
    out_ << prompt << std::flush;
    std::string line;
    if (!std::getline(in_, line)) {
        throw InputClosed();
    }
    return trim(line);
}

std::string ConsoleIO::readId(const std::string& prompt) {
    while (true) {
        const std::string value = readLine(prompt);
        if (isValidId(value)) {
            return value;
        }
        print("IDs must be 1-20 characters using letters, digits, '-' or '_'.");
    }
}

std::string ConsoleIO::readWorkshopName(const std::string& prompt) {
    while (true) {
        const std::string value = readLine(prompt);
        if (isValidWorkshopName(value)) {
            return value;
        }
        print("Workshop names must be 1-50 characters and cannot contain '|'.");
    }
}

int ConsoleIO::readIntInRange(const std::string& prompt, int min, int max) {
    while (true) {
        const std::string text = readLine(prompt);
        int value = 0;
        if (parseWholeNumber(text, value) && value >= min && value <= max) {
            return value;
        }
        print("Please enter a whole number from " + std::to_string(min) + " to " + std::to_string(max) + ".");
    }
}

void ConsoleIO::print(const std::string& line) { out_ << line << '\n'; }

std::ostream& ConsoleIO::out() { return out_; }
