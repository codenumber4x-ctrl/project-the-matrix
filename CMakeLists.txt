cmake_minimum_required(VERSION 3.28)
project(TheMatrix VERSION 0.0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)
add_compile_options(-Wall -Wextra -Wpedantic -Wconversion -Werror)

find_package(Threads REQUIRED)

add_subdirectory(core)
add_subdirectory(engine)
add_subdirectory(adapters)
add_subdirectory(python)

option(MATRIX_WINDOW "Build the window. Needs the pixi environment \"window\"" OFF)
if(MATRIX_WINDOW)
  add_subdirectory(apps/desktop)
endif()

enable_testing()
add_subdirectory(tests)
