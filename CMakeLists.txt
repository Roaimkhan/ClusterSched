cmake_minimum_required(VERSION 3.14)
project(ClusterSched CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(clustersched
    src/main.cpp
    src/scheduler.cpp
)

target_include_directories(clustersched PRIVATE include)
