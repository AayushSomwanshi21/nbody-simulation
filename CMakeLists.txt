cmake_minimum_required(VERSION 3.24)

project(nbody_sim LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(glfw3 CONFIG REQUIRED)
find_package(glad CONFIG REQUIRED)

add_executable(nbody_sim src/main.cpp)

target_link_libraries(nbody_sim PRIVATE glfw glad::glad)