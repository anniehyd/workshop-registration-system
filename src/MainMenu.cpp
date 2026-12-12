#include "MainMenu.h"

MainMenu::MainMenu(RegistrationService& service, ConsoleIO& io, Menu& studentMenu, Menu& adminMenu)
    : Menu(service, io), studentMenu_(studentMenu), adminMenu_(adminMenu) {}

std::string MainMenu::title() const { return "Campus Workshop Registration System"; }

std::vector<std::string> MainMenu::options() const { return {"Student", "Admin"}; }

void MainMenu::handleChoice(int choice) {
    switch (choice) {
        case 1: studentMenu_.run(); break;
        case 2: adminMenu_.run(); break;
        default: break;
    }
}

std::string MainMenu::backLabel() const { return "Exit"; }
