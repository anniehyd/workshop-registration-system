# Use Case Descriptions

Campus Workshop Registration and Waitlist System

Actors: **Student** (browses, registers, checks status, cancels) and **Admin** (creates workshops, views rosters and students, runs the concurrency simulation). See `uml/use-case-diagram.png`.

Students are known from the students file loaded at start-up; every student has an ID, a name and a class year (1-4). A workshop is either **in-person** (fixed capacity, waitlist with a First-Come-First-Served or Priority policy) or **online** (no seat limit, no waitlist).

| No. | Use case | Actor | Menu option | Sequence diagram |
| --- | --- | --- | --- | --- |
| UC1 | Browse Workshops | Student, Admin | Student 1 / Admin 2 | `sd-browse-workshops` |
| UC2 | Register for Workshop | Student | Student 2 | `sd-register` |
| UC3 | View Registration Status | Student | Student 3 | `sd-view-registration-status` |
| UC4 | Cancel Registration | Student | Student 4 | `sd-cancel` |
| UC5 | Create Workshop | Admin | Admin 1 | `sd-create-workshop` |
| UC6 | View Workshop Roster | Admin | Admin 3 | `sd-view-workshop-roster` |
| UC7 | View Students | Admin | Admin 4 | `sd-view-students` |
| UC8 | Run Concurrency Simulation | Admin | Admin 5 | `sd-concurrent-registration` |

## UC1 Browse Workshops

| UC Reference Name/Number | UC1 Browse Workshops |
| --- | --- |
| Overview | The actor sees every workshop with its ID, name, type, capacity, remaining seats, waitlist size and waitlist policy, sorted by ID. |
| Related use cases | UC2 Register for Workshop (the student picks a workshop ID from this list); UC5 Create Workshop (creates the workshops listed here) |
| Actors | Student, Admin |
| Preconditions | The application is running. |
| Main Flow | 1. The actor selects "Browse workshops" (Student menu) or "View all workshops" (Admin menu). <br> 2. The system retrieves all workshops. <br> 3. The system displays one row per workshop, sorted by ID. Online workshops show "Unlimited" capacity and seats and policy "-". |
| Alternative / Exception Flows | 2a. No workshop exists: the system displays "No workshops available." |
| Postconditions | No data is changed. |

## UC2 Register for Workshop

| UC Reference Name/Number | UC2 Register for Workshop |
| --- | --- |
| Overview | A student registers for a workshop with a student ID. The student is confirmed if a seat is free, otherwise added to the waitlist at the position chosen by the workshop's policy. |
| Related use cases | UC1 Browse Workshops (find the workshop ID); UC3 View Registration Status; UC4 Cancel Registration; UC8 Run Concurrency Simulation (runs many registrations at once) |
| Actors | Student |
| Preconditions | At least one workshop exists. |
| Main Flow | 1. The student selects "Register for a workshop". <br> 2. The student enters a student ID and a workshop ID. <br> 3. The system looks the student up in the student list. <br> 4. The system finds the workshop. <br> 5. The system checks that the student has no active registration in it. <br> 6. A seat is available, so the system confirms the registration. <br> 7. The system saves the change. <br> 8. The system displays the confirmation. |
| Alternative / Exception Flows | 1a. No workshop exists: the system displays "No workshops available." and the use case ends. <br> 2a. An ID format is invalid: the system shows the ID rule and asks again. <br> 3a. The student ID is not in the student list: the system says so and the use case ends. <br> 4a. The workshop does not exist: the system says so and the use case ends. <br> 5a. The student already has an active (confirmed or waitlisted) registration: the system says so and nothing changes. <br> 6a. The workshop is online: it is never full, so the registration is always confirmed. <br> 6b. The in-person workshop is full: the system adds the student to the waitlist at the position chosen by the workshop's policy (FCFS: the end; Priority: ahead of every student with a lower class year, behind those with an equal or higher one), saves, and displays the position. <br> 7a. Saving fails: the system shows an error and nothing changes. |
| Special Requirements | When several students register for the same workshop at the same time, requests are processed one at a time. Confirmed students never exceed the capacity, each student has at most one record per workshop, and the waitlist order follows the policy. A waitlisted student never displaces a confirmed one. |
| Postconditions | The student has exactly one active registration in the workshop, confirmed or waitlisted, and it is saved. |

## UC3 View Registration Status

| UC Reference Name/Number | UC3 View Registration Status |
| --- | --- |
| Overview | A student checks whether their registration in a workshop is confirmed or waitlisted, and sees the current waitlist position. |
| Related use cases | UC2 Register for Workshop (creates the registration); UC4 Cancel Registration (removes it) |
| Actors | Student |
| Preconditions | The application is running. |
| Main Flow | 1. The student selects "View my registration status". <br> 2. The student enters a student ID. <br> 3. The student enters a workshop ID. <br> 4. The system finds the student's active registration in that workshop. <br> 5. The system displays CONFIRMED, or WAITLISTED with the current waitlist position (under Priority the position can have moved back since joining). |
| Alternative / Exception Flows | 2a/3a. The ID format is invalid: the system shows the ID rule and asks again. <br> 4a. The student ID is not in the student list: the system says so. <br> 4b. The workshop does not exist: the system shows "Workshop {id} does not exist." <br> 4c. The student has no active registration: the system says so. |
| Postconditions | No data is changed. |

## UC4 Cancel Registration

| UC Reference Name/Number | UC4 Cancel Registration |
| --- | --- |
| Overview | A student cancels a confirmed seat or leaves a waitlist. Cancelling a confirmed seat of an in-person workshop promotes the student at the front of the waitlist. |
| Related use cases | UC2 Register for Workshop (creates the registration); UC3 View Registration Status |
| Actors | Student |
| Preconditions | The student has an active registration. |
| Main Flow | 1. The student selects "Cancel a registration". <br> 2. The student enters a student ID and a workshop ID. <br> 3. The system finds the student's confirmed seat and removes it. <br> 4. The workshop is in-person and the waitlist is not empty, so the system promotes the student at the front of the waitlist (the earliest joiner under FCFS, the highest class year under Priority) to confirmed. <br> 5. The system saves the cancellation and promotion as one change. <br> 6. The system displays who received the seat. |
| Alternative / Exception Flows | 3a. The student ID is not in the student list: the system says so. <br> 3b. The workshop does not exist: the system says so. <br> 3c. The student is on the waitlist: the system removes the entry, keeps the order of the others, saves, and confirms. <br> 3d. The student has no active registration: the system says so and nothing changes. <br> 4a. The waitlist is empty, or the workshop is online: the seat is released and nobody is promoted. <br> 5a. Saving fails: the system shows an error and nothing changes. |
| Postconditions | The student has no active registration in the workshop; if a waitlisted student existed, the one at the front is now confirmed. |

## UC5 Create Workshop

| UC Reference Name/Number | UC5 Create Workshop |
| --- | --- |
| Overview | The admin creates a new in-person workshop (with a capacity and a waitlist policy) or a new online workshop (no seat limit). |
| Related use cases | UC1 Browse Workshops (lists the new workshop); UC6 View Workshop Roster; UC8 Run Concurrency Simulation (needs an empty workshop) |
| Actors | Admin |
| Preconditions | The application is running. |
| Main Flow | 1. The admin selects "Create a workshop". <br> 2. The admin enters a workshop ID. <br> 3. The admin enters a name. <br> 4. The admin chooses the type: in-person. <br> 5. The admin enters a capacity (1-1000) and chooses the waitlist policy (First-Come-First-Served or Priority). <br> 6. The system checks that the ID is not already used. <br> 7. The system saves the new workshop to the data file. <br> 8. The system adds the workshop and displays a confirmation with its type, capacity and policy. |
| Alternative / Exception Flows | 2a/3a/5a. The input format is invalid: the system shows the rule and asks again. <br> 4a. The admin chooses online: no capacity or policy is asked; the workshop has no seat limit. <br> 6a. The ID already exists: the system shows "A workshop with ID {id} already exists." and the use case ends. <br> 7a. Saving fails: the system shows an error and the workshop is not created. |
| Postconditions | A new workshop with no registrations exists and is saved. |

## UC6 View Workshop Roster

| UC Reference Name/Number | UC6 View Workshop Roster |
| --- | --- |
| Overview | The admin sees one workshop's confirmed students in registration order and its waitlist in promotion order, each with name and class year. |
| Related use cases | UC5 Create Workshop; UC7 View Students (same student details); UC8 Run Concurrency Simulation (the roster shows its result) |
| Actors | Admin |
| Preconditions | The application is running. |
| Main Flow | 1. The admin selects "View workshop roster". <br> 2. The admin enters a workshop ID. <br> 3. The system displays the workshop name, type, capacity and policy, the confirmed students in registration order, and (for an in-person workshop) the waitlisted students in promotion order. Each student is shown with their name and class year. |
| Alternative / Exception Flows | 2a. The ID format is invalid: the system shows the ID rule and asks again. <br> 3a. The workshop does not exist: the system shows "Workshop {id} does not exist." <br> 3b. A list is empty: the system shows "(none)" for it. <br> 3c. The workshop is online: the system shows "Waitlist: not used for online workshops." instead of a waitlist. |
| Postconditions | No data is changed. |

## UC7 View Students

| UC Reference Name/Number | UC7 View Students |
| --- | --- |
| Overview | The admin sees every student loaded from the students file with ID, name and class year. |
| Related use cases | UC2 Register for Workshop (only listed students can register); UC6 View Workshop Roster |
| Actors | Admin |
| Preconditions | The application is running. |
| Main Flow | 1. The admin selects "View students". <br> 2. The system displays every student from the students file with ID, name and class year, sorted by ID. |
| Alternative / Exception Flows | 2a. The student list is empty: the system shows "(none)". |
| Postconditions | No data is changed. Students are read only. |

## UC8 Run Concurrency Simulation

| UC Reference Name/Number | UC8 Run Concurrency Simulation |
| --- | --- |
| Overview | The admin starts many registrations for one empty workshop at the same moment, one thread per request, and the system checks that the result is still correct. |
| Related use cases | UC2 Register for Workshop (the operation run in parallel); UC5 Create Workshop (creates the target workshop); UC6 View Workshop Roster (shows the result) |
| Actors | Admin |
| Preconditions | The target workshop exists and has no registrations; the students file has at least 2 students. |
| Main Flow | 1. The admin selects "Simulate concurrent registrations". <br> 2. The admin enters a workshop ID. <br> 3. The admin enters the number of distinct students N. <br> 4. The system takes the first N students of the student list and starts one thread per request: one for each student plus 2 duplicate requests for the first one, all released at the same moment. <br> 5. The system waits for all threads and reads the roster. <br> 6. The system checks capacity, duplicates, results against the roster, and waitlist order (FCFS: positions 1..k; Priority: class years never increase; online: nobody waitlisted). <br> 7. The system displays the report ending in "Result: PASS". |
| Alternative / Exception Flows | 2a. The workshop does not exist or already has registrations: the system says so and starts no threads. <br> 3a. N is larger than the number of known students: the system says so and starts no threads. <br> 6a. A check fails: the report shows [FAIL] for it and ends in "Result: FAIL". |
| Special Requirements | All requests go through the same locked RegistrationService methods as UC2, so the result must be the same as if the requests had been processed one after another. |
| Postconditions | An in-person workshop has min(N, capacity) confirmed students and the rest waitlisted; an online workshop has N confirmed. The result is saved to the data file. |
