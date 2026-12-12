// STUB - to be replaced by A
#include "MainMenu.h"

MainMenu::MainMenu(RegistrationService& service, ConsoleIO& io, Menu& studentMenu, Menu& adminMenu)
    : Menu(service, io), studentMenu_(studentMenu), adminMenu_(adminMenu) {}

std::string MainMenu::title() const { return ""; }
std::vector<std::string> MainMenu::options() const { return {}; }
void MainMenu::handleChoice(int) {}
std::string MainMenu::backLabel() const { return "Exit"; }
