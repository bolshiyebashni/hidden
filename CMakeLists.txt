cmake_minimum_required(VERSION 3.16)

project(DayPlanner VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(day_planner_core
    src/task.cpp
    src/storage.cpp
    src/service.cpp
    src/reminders.cpp
)
target_include_directories(day_planner_core PUBLIC include)
if(MSVC)
    target_compile_options(day_planner_core PRIVATE /W4)
else()
    target_compile_options(day_planner_core PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_executable(day_planner src/main.cpp)
target_link_libraries(day_planner PRIVATE day_planner_core)
if(WIN32)
    target_link_libraries(day_planner PRIVATE shell32)
endif()

enable_testing()
add_executable(day_planner_tests tests/test_main.cpp)
target_link_libraries(day_planner_tests PRIVATE day_planner_core)
if(MSVC)
    target_compile_options(day_planner_tests PRIVATE /W4)
else()
    target_compile_options(day_planner_tests PRIVATE -Wall -Wextra -Wpedantic)
endif()
add_test(NAME day_planner_tests COMMAND day_planner_tests)
