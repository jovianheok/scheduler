cmake_minimum_required(VERSION 3.20)
project(learning_scheduler LANGUAGES CXX)

add_executable(scheduler src/main.cpp)
target_compile_features(scheduler PRIVATE cxx_std_20)
set_target_properties(scheduler PROPERTIES CXX_EXTENSIONS OFF)
target_include_directories(scheduler PRIVATE include)
