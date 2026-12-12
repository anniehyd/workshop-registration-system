#pragma once
#include "Menu.h"

class AdminMenu : public Menu {
public:
    using Menu::Menu;

protected:
    std::string title() const override;
    std::vector<std::string> options() const override;
    void handleChoice(int choice) override;

private:
    void createWorkshop();
    void viewRoster();
    void viewStudents();
    void runSimulation();
    std::string describe(const std::string& studentId) const;  // "S1003 (Chloe Park, year 4)"
};
