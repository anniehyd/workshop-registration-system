#pragma once
#include <iostream>
#include <stdexcept>
#include <string>

// Thrown when the input stream ends (EOF), e.g. at the end of a redirected demo file.
class InputClosed : public std::runtime_error {
public:
    InputClosed() : std::runtime_error("input closed") {}
};

class ConsoleIO {
public:
    ConsoleIO(std::istream& in, std::ostream& out);

    std::string readLine(const std::string& prompt);          // prints prompt, reads a line, returns it trimmed
    std::string readId(const std::string& prompt);            // repeats until isValidId
    std::string readWorkshopName(const std::string& prompt);  // repeats until isValidWorkshopName
    int readIntInRange(const std::string& prompt, int min, int max);  // repeats until a whole number in range
    void print(const std::string& line);                      // writes line + '\n'
    std::ostream& out();

private:
    std::istream& in_;
    std::ostream& out_;
};
