cmake_minimum_required(VERSION 3.23)

project(posix-sync-prim)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
add_executable(psp)
target_sources(psp PUBLIC main.cpp)
