cmake_minimum_required(VERSION 3.24)

project(nbody_sim LANGUAGES CXX CUDA)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CUDA_STANDARD 17)
set(CMAKE_CUDA_STANDARD_REQUIRED ON)
set(CMAKE_CUDA_ARCHITECTURES native)

find_package(glfw3 CONFIG REQUIRED)
find_package(glad CONFIG REQUIRED)
find_package(glm CONFIG REQUIRED)

add_executable(nbody_sim 
    src/main.cpp
    src/camera.cpp
    src/nbody.cu
)
target_compile_options(nbody_sim PRIVATE $<$<COMPILE_LANGUAGE:CUDA>:-Xcompiler=/Zc:preprocessor>)
target_link_libraries(nbody_sim PRIVATE glfw glad::glad glm::glm)