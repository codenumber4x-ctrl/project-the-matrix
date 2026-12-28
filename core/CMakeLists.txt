# Every library is shared, so that the window and `import matrix` inside it use the same open project.
find_package(nlohmann_json 3 REQUIRED)
find_package(yaml-cpp REQUIRED)
find_package(Eigen3 REQUIRED)

find_package(Python 3.13 REQUIRED COMPONENTS Interpreter)

add_subdirectory(links)
file(GLOB_RECURSE files CONFIGURE_DEPENDS *.cpp)
set(geometry_files ${files})
list(FILTER files EXCLUDE REGEX "/core/geometry/")
list(FILTER geometry_files INCLUDE REGEX "/core/geometry/")

# Remove these lines and tests/stand_in together, once commands/session.cpp is there.
if(NOT EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/commands/session.cpp)
  list(APPEND files ${PROJECT_SOURCE_DIR}/tests/stand_in/session.cpp)
endif()

add_library(matrix_core SHARED ${files})
target_include_directories(matrix_core PUBLIC ${PROJECT_SOURCE_DIR})
target_link_libraries(matrix_core PUBLIC nlohmann_json::nlohmann_json PRIVATE yaml-cpp::yaml-cpp matrix_wire)
target_compile_definitions(matrix_core PRIVATE MATRIX_PYTHON="${Python_EXECUTABLE}"
  MATRIX_PYTHON_FOLDER="${PROJECT_BINARY_DIR}/python")

add_library(matrix_geometry_lib SHARED ${geometry_files})
target_link_libraries(matrix_geometry_lib PUBLIC matrix_core PRIVATE Threads::Threads Eigen3::Eigen)

# Many .vtu files are packed. Without zlib they are refused with a clear message.
find_package(ZLIB)
if(ZLIB_FOUND)
  target_link_libraries(matrix_geometry_lib PRIVATE ZLIB::ZLIB)
  target_compile_definitions(matrix_geometry_lib PRIVATE MATRIX_ZLIB)
endif()
