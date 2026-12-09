#pragma once
#include "Menu.h"

class StudentMenu : public Menu {
public:
    using Menu::Menu;

protected:
    std::string title() const override;
    std::vector<std::string> options() const override;
    void handleChoice(int choice) override;

private:
    void registerForWorkshop();
    void viewStatus();
    void cancelRegistration();
};
