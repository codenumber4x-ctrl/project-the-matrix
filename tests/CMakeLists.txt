# Every .cpp in a folder becomes part of that folder's test program. The anatomy is downloaded, not stored.
find_package(Catch2 3 REQUIRED)
include(Catch)

foreach(folder unit failure tools verification integration validation end-to-end)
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
  target_compile_definitions(matrix_tests_integration PRIVATE MATRIX_PRELOAD="${preload}")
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

# These files are private, so their tests show as "Disabled" where they are missing.
if(DEFINED ENV{MATRIX_ANATOMY})
  set(anatomy $ENV{MATRIX_ANATOMY})
else()
  set(anatomy ${PROJECT_SOURCE_DIR}/.anatomy)
endif()
foreach(line "body_cases|body-cases/complete|Run: bash packaging/anatomy/fetch_body_cases.sh"
    "ear_shapes|ear/complete|Run: bash packaging/anatomy/fetch_ear.sh"
    "ear_cases|ear-cases/SHA256SUMS|Run: pixi run matrix-python examples/mesh_ear.py .anatomy/ear-cases 2")
  string(REPLACE "|" ";" line "${line}")
  list(GET line 0 name)
  list(GET line 1 file)
  list(GET line 2 help)
  if(NOT EXISTS ${anatomy}/${file})
    message(STATUS "The test ${name} is off. ${help}")
    set_tests_properties("integration: python test_${name}" PROPERTIES DISABLED TRUE)
  endif()
endforeach()

if(MATRIX_WINDOW)
  add_subdirectory(window)
endif()
