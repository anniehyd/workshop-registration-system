cmake_minimum_required(VERSION 3.16)
project(WorkshopRegistration LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Threads REQUIRED)

if(MSVC)
  add_compile_options(/W4)
else()
  add_compile_options(-Wall -Wextra -pedantic)
endif()

add_library(workshop_core
  src/Registration.cpp
  src/StudentDirectory.cpp
  src/WaitlistPolicy.cpp
  src/Workshop.cpp
  src/InPersonWorkshop.cpp
  src/OnlineWorkshop.cpp
  src/RegistrationService.cpp
  src/FileStorage.cpp
  src/ConcurrencySimulator.cpp
  src/ConsoleIO.cpp
  src/Menu.cpp
  src/MainMenu.cpp
  src/StudentMenu.cpp
  src/AdminMenu.cpp
)
target_include_directories(workshop_core PUBLIC include)
target_link_libraries(workshop_core PUBLIC Threads::Threads)

add_executable(workshop_app src/main.cpp)
target_link_libraries(workshop_app PRIVATE workshop_core)

enable_testing()
foreach(test_name test_workshop test_waitlist_policy test_registration_service test_menus test_file_storage test_concurrency)
  add_executable(${test_name} tests/${test_name}.cpp)
  target_include_directories(${test_name} PRIVATE tests)
  target_link_libraries(${test_name} PRIVATE workshop_core)
  add_test(NAME ${test_name} COMMAND ${test_name})
endforeach()
