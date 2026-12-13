# Campus Workshop Registration and Waitlist System

OOP Final Project — a C++17 command-line application.

## Overview

Students browse a list of campus workshops, see each workshop's type, capacity and remaining seats, and register with their student ID. Students and sample workshops come from local data files that the program reads when it launches. There are two workshop types that share a common `Workshop` base class: an **in-person** workshop has a fixed capacity and a waitlist, and an **online** workshop has no seat limit, so every registration is confirmed immediately. Each in-person workshop uses one of two waitlist policies: **First-Come-First-Served** or **Priority** (highest class year first, ties by join order). A student can check whether a registration is confirmed or waitlisted and cancel it; cancelling a confirmed seat promotes the next waitlisted student. All changes are saved to a local file and restored on restart. An **Admin** can create workshops, view rosters and run a built-in multi-threaded simulation of simultaneous registrations.

## Features

1. Students are loaded from a read-only students file (ID, name, class year 1-4). Registrations, status checks and cancellations with an unknown student ID are rejected.
2. Two workshop types (`InPersonWorkshop`, `OnlineWorkshop`) derived from the abstract `Workshop`: in-person has a capacity of 1-1000 and a waitlist; online never fills up and never has a waitlist.
3. If a seat is available, a registration is confirmed immediately; if an in-person workshop is full, the student joins its waitlist and is told their position.
4. Two waitlist policies (`FcfsPolicy`, `PriorityPolicy`) behind the abstract `WaitlistPolicy`: FCFS puts a newcomer at the back; Priority puts them ahead of every student with a lower class year and behind students with an equal or higher one. The waitlist is always kept in promotion order, so position 1 is promoted next. Neither policy ever removes a student who already has a confirmed seat.
5. A student has at most one active registration (confirmed or waitlisted) per workshop. Unknown workshops and duplicate registrations are rejected.
6. Cancelling a confirmed seat promotes the waitlist front (if any); leaving the waitlist removes only that entry, everyone else keeps their order.
7. Invariant: if an in-person workshop has a waitlist, all of its seats are taken.
8. Every successful create, register and cancel is saved immediately; restarting restores workshops, confirmed lists and waitlist order. Class years are re-read from the students file, so the Priority policy keeps working after a restart.
9. Concurrent requests are serialized by a mutex: capacity is never exceeded, no student is recorded twice, and the waitlist order follows the policy.

## Requirements

- A C++17 compiler: g++ 9+, clang 10+, or Visual Studio 2019+
- CMake 3.16 or newer

## Build and Run

```bash
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
./build/workshop_app                                   # data/workshop_data.txt + data/students.txt
./build/workshop_app my_data.txt my_students.txt       # other files
```

Run the program from the repository folder so the default `data/` paths resolve. The students file must exist; the workshop data file is created on the first save.

**Windows with MinGW (g++):** add the generator to the first command, `cmake -S . -B build -G "MinGW Makefiles"`, and run the program as `.\build\workshop_app.exe`.

**Windows with Visual Studio:** the program is built at `build\Debug\workshop_app.exe`; run tests with `ctest --test-dir build -C Debug`.

**Without CMake** (main program only):

```bash
g++ -std=c++17 -Wall -Wextra -Iinclude src/*.cpp -pthread -o workshop_app
```

## Using the Application

```text
=== Campus Workshop Registration System ===
1. Student
2. Admin
0. Exit
```

| Menu | Options |
| --- | --- |
| Student | Browse workshops · Register for a workshop · View my registration status · Cancel a registration |
| Admin | Create a workshop · View all workshops · View workshop roster · View all students · Simulate concurrent registrations |

Creating a workshop asks for the type (in-person or online); an in-person workshop also asks for the capacity and the waitlist policy.

Input rules:

- Student and workshop IDs: 1-20 characters, letters, digits, `-` or `_`; case-sensitive.
- Workshop and student names: 1-50 characters, no leading/trailing spaces, no `|`.
- Capacity: a whole number from 1 to 1000. Class year: 1 (first year) to 4 (senior).

Invalid input is rejected with a message and asked for again.

## Data Files

Both files are plain text, one record per line, fields separated by `|`. Blank lines and lines starting with `#` are ignored.

**Students file** (`data/students.txt`, read only; 12 sample students are included):

```text
# Campus Workshop Registration students v1
STUDENT|S1001|Alice Chen|1
STUDENT|S1003|Chloe Park|4
```

**Workshop data file** (`data/workshop_data.txt`, rewritten after every change; four sample workshops are included). Each workshop's confirmed students (in registration order) are written before its waitlist (in promotion order):

```text
# Campus Workshop Registration data v2
WORKSHOP|W01|Intro to Git|IN_PERSON|2|FCFS
CONFIRMED|W01|S1002
CONFIRMED|W01|S1003
WAITLIST|W01|S1004
WORKSHOP|W02|Resume Clinic|IN_PERSON|1|PRIORITY
WORKSHOP|W03|Remote Python|ONLINE
```

Every student ID in a registration must exist in the students file. The old v1 line `WORKSHOP|W01|Intro to Git|2` is still accepted as an in-person FCFS workshop. Saving writes a temporary file first and then replaces the old file in one step, so a crash during saving never leaves a half-written data file. Loading checks every line and reports corrupt data with its line number.

## Concurrency Model

- `RegistrationService` holds one `std::mutex`. Every public method locks it for its whole duration, so "look up student → check for duplicates → check capacity → change → save" is one indivisible step. Two threads can never both see "one seat left".
- **Save-then-commit:** a change is made on a polymorphic copy (`Workshop::clone()`), saved, and only then written back to memory. If saving fails, memory is unchanged.
- A cancellation and the resulting promotion happen inside the same locked step and are saved as one change.
- **Simulation (Admin → 5):** takes the first N students of the students file and starts one `std::thread` per request — N distinct students plus 2 duplicate requests from the first student — all released at the same moment. It then checks four properties: capacity respected, no duplicate records, results match the roster, and waitlist order valid (FCFS: positions are exactly 1..k; Priority: class years never increase down the waitlist; online: nobody waitlisted).
- Concurrency is within one running program. Two separate program instances must not share the same data file at the same time.

## Demo

The demo runs the program three times on a fresh data file (`demo/demo_data.txt`) with the sample students, which is the same as restarting it twice:

```bash
demo/run_demo.sh                                       # macOS / Linux / Git Bash
APP=./build/workshop_app.exe demo/run_demo.sh          # Git Bash with MinGW
powershell -ExecutionPolicy Bypass -File demo\run_demo.ps1   # Windows PowerShell
```

| Run | What happens | Expected result |
| --- | --- | --- |
| 1 | Admin creates W01 (in-person, capacity 0 is rejected, then 2, FCFS), W02 (in-person, capacity 1, Priority) and W03 (online); duplicate W01 is rejected. S1001–S1004 register for W01; S1001 again; unknown S9999. S1001–S1005 register for W02. S1001, S1002 register for W03. | W01: S1001, S1002 confirmed; S1003, S1004 waitlisted at 1 and 2; "already has an active registration"; "not in the student list". W02: S1001 (year 1) confirmed; S1003 (year 4) jumps to position 1 ahead of S1002 (year 2); S1005 (year 4) lands at 2 behind S1003. W03: both confirmed. |
| 2 | After restart: S1003 status; S1001 cancels W01; S1004 status, then leaves the waitlist; S1002 cancels. S1001 cancels W02. S1001 cancels W03. Admin creates W04 (capacity 3, FCFS), simulates 10 students, views the W02 roster. | S1003 still waitlisted 1, then promoted; S1004 waitlisted 1, then removed; seat released when nobody waits. W02: S1003 (highest class year) promoted; waitlist S1005, S1004, S1002. W03: seat released, nobody promoted. Simulation ends with "Result: PASS" (3 confirmed, 7 waitlisted, 2 already registered). |
| 3 | After restart: view the W01–W04 rosters and the student list. | Rosters identical to run 2 (names and class years shown); 12 students listed. |

Which simulated students win the 3 seats can differ between runs; the counts and checks do not.

## Tests

```bash
ctest --test-dir build --output-on-failure
```

| Test | What it covers |
| --- | --- |
| `test_workshop` | In-person seats, waitlist positions, removal keeping order, promotion edge cases; online workshop never full and never waitlists; polymorphic clone |
| `test_waitlist_policy` | FCFS appends; Priority orders by class year with ties by join order, promotes the highest class year, never displaces a confirmed student |
| `test_registration_service` | Create / register / cancel / status / roster rules, unknown students, invalid input, online and Priority workshops, save failures leave state unchanged, restore from storage, a 20-thread check |
| `test_menus` | Input validation, every menu message, a full scripted session, roster with names and class years, student list, save-error message, simulation from the menu, end of input |
| `test_file_storage` | Students file parsing and 8 kinds of corrupt student records; workshop round trip and exact v2 file format, v1 compatibility, comments and Windows line endings, 16 kinds of corrupt data files, line numbers in errors, safe overwrite |
| `test_concurrency` | Simulation results for FCFS, Priority and online workshops, 30 repeated runs, concurrent cancellations with registrations, results after a restart |

## Project Structure

```text
include/   shared headers (the interfaces every part is built on)
src/       implementations and main.cpp
tests/     six test programs and TestUtil.h
data/      sample students file and sample workshop data file
demo/      demo input files and run scripts
docs/      use-cases.md and uml/ (PlantUML sources and PNG exports)
```

## Design

| Layer | Classes | Responsibility |
| --- | --- | --- |
| Interface | `ConsoleIO`, `Menu`, `MainMenu`, `StudentMenu`, `AdminMenu` | Input, validation messages, output |
| Business | `RegistrationService`, `Workshop`, `InPersonWorkshop`, `OnlineWorkshop`, `WaitlistPolicy`, `FcfsPolicy`, `PriorityPolicy`, `Registration`, `Student`, `StudentDirectory` | Registration rules, waitlist policies, promotion, locking |
| Storage | `Storage` (interface), `FileStorage` | Loading students, saving and loading workshops |
| Demonstration | `ConcurrencySimulator`, `SimulationReport` | Multi-threaded registration test |

OOP principles used:

- **Encapsulation:** a workshop's lists are private; they change only through methods that keep the rules (no duplicates, no overbooking). Students are immutable once loaded.
- **Inheritance and polymorphism:** `InPersonWorkshop` and `OnlineWorkshop` derive from the abstract `Workshop`; the service only ever talks to `Workshop`, and `isFull()`, `addToWaitlist()` and `promoteFromWaitlist()` behave differently per type. `StudentMenu`, `AdminMenu` and `MainMenu` derive from the abstract `Menu`, which implements the **Template Method** pattern (`run()` is fixed; subclasses supply `title()`, `options()`, `handleChoice()`).
- **Strategy pattern:** `InPersonWorkshop` delegates the waitlist order to a `WaitlistPolicy` (`FcfsPolicy` or `PriorityPolicy`), chosen when the workshop is created.
- **Dependency inversion:** `RegistrationService` depends on the abstract `Storage`, so tests use `InMemoryStorage` and the program uses `FileStorage`.
- **Single responsibility:** the interface never applies business rules, the service never prints, and storage only reads and writes.

UML diagrams are in `docs/uml/`: use case diagram, class diagram, and sequence diagrams for all eight use cases (Browse Workshops, Register, View Registration Status, Cancel, Create Workshop, View Workshop Roster, View Students, Concurrent Registration). Use case descriptions are in `docs/use-cases.md`. Re-export the PNGs from the `.puml` sources after a change (for example `plantuml docs/uml/*.puml`).

## Team

| Member | Role | Responsibilities |
| --- | --- | --- |
| TonyZibo Zhou | A | Interface and Admin menus, use case diagram, Create Workshop sequence diagram |
| Annie Hang | B | Registration rules, workshop types, waitlist policies and locking, Register and Cancel sequence diagrams |
| Xiao Lan | C | File storage, students file, concurrency simulation, integration, demo, class diagram, Concurrent Registration sequence diagram |