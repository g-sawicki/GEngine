cmake_minimum_required(VERSION 3.30)

project(GEngine LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)

add_subdirectory(External)
add_subdirectory(GEngine)
add_subdirectory(Samples/Playground)
