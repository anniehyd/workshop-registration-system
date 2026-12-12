#include <iostream>
#include <string>

#include "AdminMenu.h"
#include "ConsoleIO.h"
#include "FileStorage.h"
#include "MainMenu.h"
#include "RegistrationService.h"
#include "StudentMenu.h"

// Usage: workshop_app [dataFile] [studentsFile]
//   dataFile     workshops and registrations, rewritten after every change (default data/workshop_data.txt)
//   studentsFile the known students, read only                            (default data/students.txt)
int main(int argc, char* argv[]) {
    const std::string dataPath = (argc > 1) ? argv[1] : "data/workshop_data.txt";
    const std::string studentsPath = (argc > 2) ? argv[2] : "data/students.txt";
    FileStorage storage(dataPath, studentsPath);
    try {
        RegistrationService service(storage);  // loads students and saved workshops
        ConsoleIO io(std::cin, std::cout);
        StudentMenu studentMenu(service, io);
        AdminMenu adminMenu(service, io);
        MainMenu mainMenu(service, io, studentMenu, adminMenu);
        io.print("Data file: " + dataPath);
        io.print("Students file: " + studentsPath + " (" + std::to_string(service.listStudents().size()) +
                 " students)");
        mainMenu.run();
        io.print("Goodbye.");
    } catch (const StorageError& e) {
        std::cerr << "Error: could not load data: " << e.what() << '\n';
        return 1;
    } catch (const InputClosed&) {
        std::cout << "\nGoodbye.\n";
    }
    return 0;
}
