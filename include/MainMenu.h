#pragma once
#include "Menu.h"

class MainMenu : public Menu {
public:
    MainMenu(RegistrationService& service, ConsoleIO& io, Menu& studentMenu, Menu& adminMenu);

protected:
    std::string title() const override;
    std::vector<std::string> options() const override;
    void handleChoice(int choice) override;
    std::string backLabel() const override;  // "Exit"

private:
    Menu& studentMenu_;
    Menu& adminMenu_;
};
