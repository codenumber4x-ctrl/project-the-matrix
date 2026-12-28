# Every .cpp in a folder becomes part of that folder's test program. The anatomy is downloaded, not stored.
find_package(Catch2 3 REQUIRED)
include(Catch)

foreach(folder unit failure tools verification integration swap validation end-to-end)
  file(GLOB files CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/${folder}/*.cpp)
  if(NOT files)
    continue()
  endif()
  set(program matrix_tests_${folder})
  add_executable(${program} ${files})
  # Unit tests must not need an adapter.
  target_link_libraries(${program} PRIVATE Catch2::Catch2WithMain
    $<IF:$<STREQUAL:${folder},unit>,matrix_geometry_lib,matrix_adapters>)
  target_compile_definitions(${program} PRIVATE MATRIX_SOURCE_FOLDER="${PROJECT_SOURCE_DIR}")
  catch_discover_tests(${program} TEST_PREFIX "${folder}: " ADD_TAGS_AS_LABELS
    WORKING_DIRECTORY ${PROJECT_SOURCE_DIR} PROPERTIES TIMEOUT 600)
endforeach()
add_dependencies(matrix_tests_integration matrix-engine)

# A solver and a mesher made for tests. They add themselves when their library is loaded, so nothing else
# knows them.
file(GLOB files CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/swap/stand_in/*.cpp)
add_library(matrix_stand_in SHARED ${files})
target_link_libraries(matrix_stand_in PRIVATE matrix_engine)
target_link_options(matrix_tests_swap PRIVATE "LINKER:--no-as-needed")
target_link_libraries(matrix_tests_swap PRIVATE matrix_stand_in)
add_dependencies(matrix_tests_swap matrix-engine)

# Python tests, one program per file. They use the Python package in the build folder.
find_package(Python 3.13 REQUIRED COMPONENTS Interpreter)
set(environment "PYTHONPATH=${PROJECT_BINARY_DIR}/python" "PYTHONSAFEPATH=1" "PYTHONNOUSERSITE=1")
if(CMAKE_CXX_FLAGS MATCHES "fsanitize=address")
  # Python itself is not built with the memory checks, so they must be there before it starts. Python
  # keeps memory until its end on purpose, so leaks are not looked for.
  foreach(library asan stdc++)
    execute_process(COMMAND ${CMAKE_CXX_COMPILER} -print-file-name=lib${library}.so
      OUTPUT_VARIABLE path OUTPUT_STRIP_TRAILING_WHITESPACE)
    list(APPEND preload ${path})
  endforeach()
  list(JOIN preload ":" preload)
  list(APPEND environment "LD_PRELOAD=${preload}" "ASAN_OPTIONS=detect_leaks=0")
endif()
file(GLOB files CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/*/test_*.py)
foreach(file ${files})
  get_filename_component(name ${file} NAME_WE)
  get_filename_component(folder ${file} DIRECTORY)
  get_filename_component(folder ${folder} NAME)
  add_test(NAME "${folder}: python ${name}"
    COMMAND ${Python_EXECUTABLE} -m pytest -q -p no:cacheprovider ${file} WORKING_DIRECTORY ${PROJECT_SOURCE_DIR})
  set_tests_properties("${folder}: python ${name}" PROPERTIES TIMEOUT 900 LABELS "python;ftetwild;febio"
    ENVIRONMENT "${environment}")
endforeach()

# The stored cases are in a private dataset, so this test shows as "Disabled" where they are missing.
if(DEFINED ENV{MATRIX_ANATOMY})
  set(anatomy $ENV{MATRIX_ANATOMY})
else()
  set(anatomy ${PROJECT_SOURCE_DIR}/.anatomy)
endif()
if(NOT EXISTS ${anatomy}/body-cases/complete)
  message(STATUS "The test of the stored body cases is off. Run: bash packaging/anatomy/fetch_body_cases.sh")
  set_tests_properties("integration: python test_body_cases" PROPERTIES DISABLED TRUE)
endif()

# OpenFOAM comes from an environment of its own, so the tests of a flow show as "Disabled" where it is missing.
set(without_openfoam FALSE)
if(NOT EXISTS ${PROJECT_SOURCE_DIR}/.tools/openfoam/bin/blockMesh)
  message(STATUS "The tests of a flow are off. Run: pixi run -e openfoam openfoam")
  set(without_openfoam TRUE)
  # The tests of a C++ program are known only once it is built, so this is read after them.
  file(WRITE ${CMAKE_CURRENT_BINARY_DIR}/without_openfoam.cmake
    "set_tests_properties(\"swap: TST-TOOL-133 the solver of a flow follows the same rules\" PROPERTIES DISABLED TRUE)\n")
  set_property(DIRECTORY APPEND PROPERTY TEST_INCLUDE_FILES ${CMAKE_CURRENT_BINARY_DIR}/without_openfoam.cmake)
endif()
set_tests_properties("integration: python test_flow" PROPERTIES
  LABELS "python;engine;openfoam" DISABLED ${without_openfoam})

# Mitsuba has an environment of its own too.
set(without_mitsuba FALSE)
if(NOT EXISTS ${PROJECT_SOURCE_DIR}/.pixi/envs/render/bin/python)
  message(STATUS "The test of real pictures is off. Run: pixi install -e render")
  set(without_mitsuba TRUE)
endif()
set_tests_properties("integration: python test_render" PROPERTIES LABELS python DISABLED ${without_mitsuba})

# What every program that knows the stand-ins loads first. The memory checks must be the very first.
set(stand_in ${preload} $<TARGET_FILE:matrix_stand_in>)
list(JOIN stand_in ":" stand_in)
target_compile_definitions(matrix_tests_swap PRIVATE MATRIX_STAND_IN="${stand_in}")
set_property(TEST "swap: python test_stand_in" APPEND PROPERTY
  ENVIRONMENT "MATRIX_STAND_IN=$<TARGET_FILE:matrix_stand_in>")

if(MATRIX_WINDOW)
  add_subdirectory(window)
endif()
