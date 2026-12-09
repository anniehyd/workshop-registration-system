// STUB - to be replaced by C
#include "ConcurrencySimulator.h"

bool SimulationReport::passed() const { return false; }
std::vector<std::string> SimulationReport::toLines() const { return {}; }

ConcurrencySimulator::ConcurrencySimulator(RegistrationService& service) : service_(service) {}

SimulationReport ConcurrencySimulator::run(const std::string&, int, int, const std::string&) { return {}; }
