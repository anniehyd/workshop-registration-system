# Use Case Descriptions

Campus Workshop Registration and Waitlist System

## UC1 Browse Workshops
<!-- A -->

## UC2 Register for Workshop

| UC Reference Name/Number | UC2 – Register for Workshop |
|---|---|
| **Overview** | A student enters a student ID and a workshop ID to register. The system checks that the student is in the students file, that the workshop exists, and that the student has no active registration (confirmed or waitlisted) for that workshop. If a seat is available, the registration is confirmed immediately; an online workshop has no seat limit, so it always confirms. If an in-person workshop is full, the student is added to its waitlist at the position chosen by the workshop's policy (First-Come-First-Served: at the back; Priority: ahead of every student with a lower class year, ties by join order) and is told that position. Every successful registration is saved to the data file before it takes effect. Unknown student IDs, unknown workshops and duplicate registrations are rejected with a message and nothing is changed. Requests that arrive at the same time are processed one at a time, so capacity is never exceeded. |
| **Related use cases** | UC1 Browse Workshops (the student finds the workshop ID and remaining seats), UC3 View Registration Status (check the result later), UC4 Cancel Registration (ends the registration created here) |
| **Actors** | Student |

## UC3 View Registration Status
<!-- A -->

## UC4 Cancel Registration

| UC Reference Name/Number | UC4 – Cancel Registration |
|---|---|
| **Overview** | A student enters a student ID and a workshop ID to cancel an active registration. If the student holds a confirmed seat, the seat is released; for an in-person workshop with a waitlist, the system automatically promotes the student at the front of the waitlist to a confirmed seat (the earliest joiner under First-Come-First-Served, the highest class year under Priority). If the waitlist is empty, or the workshop is online, the seat simply becomes available for future registrations. If the student is on the waitlist, only that entry is removed and the remaining students keep their order. The cancellation and any promotion are saved to the data file as one change. Unknown student IDs, unknown workshops, and students with no active registration for the workshop are rejected with a message and nothing is changed. |
| **Related use cases** | UC2 Register for Workshop (creates the registration being cancelled), UC3 View Registration Status (a promoted student sees the new status) |
| **Actors** | Student |

## UC5 Create Workshop
<!-- A -->

## UC6 View Workshop Roster
<!-- A -->

## UC7 Run Concurrency Simulation
<!-- C -->
