#pragma once
#include <string>
#include <vector>
#include "ConsoleIO.h"
#include "RegistrationService.h"

// Template Method pattern: run() drives the loop; subclasses supply title, options and actions.
class Menu {
public:
    Menu(RegistrationService& service, ConsoleIO& io);
    virtual ~Menu() = default;
    void run();  // loops until the user picks 0; catches StorageError per action; lets InputClosed propagate

protected:
    virtual std::string title() const = 0;
    virtual std::vector<std::string> options() const = 0;  // displayed as 1..n
    virtual void handleChoice(int choice) = 0;              // choice is in 1..n
    virtual std::string backLabel() const;                 // label of option 0, default "Back"
    void printWorkshopTable();                              // shared by StudentMenu and AdminMenu

    RegistrationService& service_;
    ConsoleIO& io_;
};
