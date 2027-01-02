cmake_minimum_required(VERSION 3.20)
project(learning_scheduler LANGUAGES CXX)

add_executable(scheduler 
    src/main.cpp 
    src/scheduler.cpp
    src/simulator.cpp
    )
target_compile_features(scheduler PRIVATE cxx_std_20)
set_target_properties(scheduler PROPERTIES CXX_EXTENSIONS OFF)
target_include_directories(scheduler PRIVATE include)

add_executable(scheduler_tests
    tests/scheduler_tests.cpp
    src/scheduler.cpp
    src/simulator.cpp
)
target_compile_features(scheduler_tests PRIVATE cxx_std_20)
set_target_properties(scheduler_tests PROPERTIES CXX_EXTENSIONS OFF)
target_include_directories(scheduler_tests PRIVATE include)
enable_testing()
add_test(NAME scheduler_tests COMMAND scheduler_tests)
