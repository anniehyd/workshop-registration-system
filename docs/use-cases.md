# Use Case Descriptions

Campus Workshop Registration and Waitlist System

Actors: **Student** (browses, registers, checks status, cancels) and **Admin** (creates workshops, views rosters and students, runs the concurrency simulation). See `uml/use-case-diagram.png`.

Students are known from the students file loaded at start-up; every student has an ID, a name and a class year (1-4). A workshop is either **in-person** (fixed capacity, waitlist with a First-Come-First-Served or Priority policy) or **online** (no seat limit, no waitlist).

## UC1 Browse Workshops

| Item | Description |
| --- | --- |
| Actor | Student, Admin |
| Precondition | The application is running. |
| Main Flow | 1. The actor selects "Browse workshops" (Student menu) or "View all workshops" (Admin menu). <br> 2. The system retrieves all workshops. <br> 3. The system displays each workshop's ID, name, type, capacity, remaining seats, waitlist size and waitlist policy, sorted by ID. Online workshops show "unlimited" seats and no policy. |
| Alternative / Exception Flows | 2a. No workshop exists: the system displays "No workshops available." |
| Postcondition | No data is changed. |

## UC2 Register for Workshop

| Item | Description |
| --- | --- |
| Actor | Student |
| Precondition | At least one workshop exists. |
| Main Flow | 1. The student selects "Register for a workshop". <br> 2. The student enters a student ID and a workshop ID. <br> 3. The system looks the student up in the student list. <br> 4. The system finds the workshop. <br> 5. The system checks that the student has no active registration in it. <br> 6. A seat is available, so the system confirms the registration. <br> 7. The system saves the change. <br> 8. The system displays the confirmation. |
| Alternative / Exception Flows | 2a. An ID format is invalid: the system shows the ID rule and asks again. <br> 3a. The student ID is not in the student list: the system says so and the use case ends. <br> 4a. The workshop does not exist: the system says so and the use case ends. <br> 5a. The student already has an active (confirmed or waitlisted) registration: the system says so and nothing changes. <br> 6a. The workshop is online: it is never full, so the registration is always confirmed. <br> 6b. The in-person workshop is full: the system adds the student to the waitlist at the position chosen by the workshop's policy (FCFS: the end; Priority: ahead of every student with a lower class year, behind those with an equal or higher one), saves, and displays the position. <br> 7a. Saving fails: the system shows an error and nothing changes. |
| Special Requirements | When several students register for the same workshop at the same time, requests are processed one at a time. Confirmed students never exceed the capacity, each student has at most one record per workshop, and the waitlist order follows the policy. A waitlisted student never displaces a confirmed one. |
| Postcondition | The student has exactly one active registration in the workshop, confirmed or waitlisted, and it is saved. |

## UC3 View Registration Status

| Item | Description |
| --- | --- |
| Actor | Student |
| Precondition | The application is running. |
| Main Flow | 1. The student selects "View my registration status". <br> 2. The student enters a student ID. <br> 3. The student enters a workshop ID. <br> 4. The system finds the student's active registration in that workshop. <br> 5. The system displays CONFIRMED, or WAITLISTED with the current waitlist position (under Priority the position can have moved back since joining). |
| Alternative / Exception Flows | 2a/3a. The ID format is invalid: the system shows the ID rule and asks again. <br> 4a. The student ID is not in the student list: the system says so. <br> 4b. The workshop does not exist: the system shows "Workshop {id} does not exist." <br> 4c. The student has no active registration: the system says so. |
| Postcondition | No data is changed. |

## UC4 Cancel Registration

| Item | Description |
| --- | --- |
| Actor | Student |
| Precondition | The student has an active registration. |
| Main Flow | 1. The student selects "Cancel a registration". <br> 2. The student enters a student ID and a workshop ID. <br> 3. The system finds the student's confirmed seat and removes it. <br> 4. The workshop is in-person and the waitlist is not empty, so the system promotes the student at the front of the waitlist (the earliest joiner under FCFS, the highest class year under Priority) to confirmed. <br> 5. The system saves the cancellation and promotion as one change. <br> 6. The system displays who received the seat. |
| Alternative / Exception Flows | 3a. The student ID is not in the student list: the system says so. <br> 3b. The workshop does not exist: the system says so. <br> 3c. The student is on the waitlist: the system removes the entry, keeps the order of the others, saves, and confirms. <br> 3d. The student has no active registration: the system says so and nothing changes. <br> 4a. The waitlist is empty, or the workshop is online: the seat is released and nobody is promoted. <br> 5a. Saving fails: the system shows an error and nothing changes. |
| Postcondition | The student has no active registration in the workshop; if a waitlisted student existed, the one at the front is now confirmed. |

## UC5 Create Workshop

| Item | Description |
| --- | --- |
| Actor | Admin |
| Precondition | The application is running. |
| Main Flow | 1. The admin selects "Create a workshop". <br> 2. The admin enters a workshop ID. <br> 3. The admin enters a name. <br> 4. The admin chooses the type: in-person. <br> 5. The admin enters a capacity (1-1000) and chooses the waitlist policy (First-Come-First-Served or Priority). <br> 6. The system checks that the ID is not already used. <br> 7. The system saves the new workshop to the data file. <br> 8. The system adds the workshop and displays a confirmation with its type, capacity and policy. |
| Alternative / Exception Flows | 2a/3a/5a. The input format is invalid: the system shows the rule and asks again. <br> 4a. The admin chooses online: no capacity or policy is asked; the workshop has no seat limit. <br> 6a. The ID already exists: the system shows "A workshop with ID {id} already exists." and the use case ends. <br> 7a. Saving fails: the system shows an error and the workshop is not created. |
| Postcondition | A new workshop with no registrations exists and is saved. |

## UC6 View Workshop Roster

| Item | Description |
| --- | --- |
| Actor | Admin |
| Precondition | The application is running. |
| Main Flow | 1. The admin selects "View workshop roster". <br> 2. The admin enters a workshop ID. <br> 3. The system displays the workshop name, type, capacity and policy, the confirmed students in registration order, and (for an in-person workshop) the waitlisted students in promotion order. Each student is shown with their name and class year. |
| Alternative / Exception Flows | 3a. The workshop does not exist: the system shows "Workshop {id} does not exist." <br> 3b. A list is empty: the system shows "(none)" for it. <br> 3c. The workshop is online: no waitlist section is shown. |
| Postcondition | No data is changed. |

## UC7 View Students

| Item | Description |
| --- | --- |
| Actor | Admin |
| Precondition | The application is running. |
| Main Flow | 1. The admin selects "View all students". <br> 2. The system displays every student from the students file with ID, name and class year, sorted by ID. |
| Postcondition | No data is changed. |

## UC8 Run Concurrency Simulation

| Item | Description |
| --- | --- |
| Actor | Admin |
| Precondition | The target workshop exists and has no registrations; the students file has at least 2 students. |
| Main Flow | 1. The admin selects "Simulate concurrent registrations". <br> 2. The admin enters a workshop ID. <br> 3. The admin enters the number of distinct students N (2 to the number of known students). <br> 4. The system takes the first N students of the student list and starts one thread per request: one for each student plus 2 duplicate requests for the first one, all released at the same moment. <br> 5. The system waits for all threads and reads the roster. <br> 6. The system checks capacity, duplicates, results against the roster, and waitlist order (FCFS: positions 1..k; Priority: class years never increase; online: nobody waitlisted). <br> 7. The system displays the report ending in "Result: PASS". |
| Alternative / Exception Flows | 2a. The workshop does not exist or already has registrations: the system says so and starts no threads. <br> 6a. A check fails: the report shows [FAIL] for it and ends in "Result: FAIL". |
| Postcondition | An in-person workshop has min(N, capacity) confirmed students and the rest waitlisted; an online workshop has N confirmed. The result is saved to the data file. |
