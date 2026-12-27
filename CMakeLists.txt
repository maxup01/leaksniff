cmake_minimum_required(VERSION 3.30)

project(reforge CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_executable(reforge src/main.cpp)
