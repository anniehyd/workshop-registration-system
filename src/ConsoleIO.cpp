// STUB - to be replaced by A
#include "ConsoleIO.h"

ConsoleIO::ConsoleIO(std::istream& in, std::ostream& out) : in_(in), out_(out) {}

std::string ConsoleIO::readLine(const std::string&) { return ""; }
std::string ConsoleIO::readId(const std::string&) { return ""; }
std::string ConsoleIO::readWorkshopName(const std::string&) { return ""; }
int ConsoleIO::readIntInRange(const std::string&, int min, int) { return min; }
void ConsoleIO::print(const std::string&) {}
std::ostream& ConsoleIO::out() { return out_; }
