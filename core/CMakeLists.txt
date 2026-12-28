# Every library is shared, so that the window and `import matrix` inside it use the same open project.
find_package(nlohmann_json 3 REQUIRED)
find_package(yaml-cpp REQUIRED)
find_package(Eigen3 REQUIRED)

add_subdirectory(links)
file(GLOB_RECURSE files CONFIGURE_DEPENDS *.cpp)
set(geometry_files ${files})
list(FILTER files EXCLUDE REGEX "/core/geometry/")
list(FILTER geometry_files INCLUDE REGEX "/core/geometry/")

add_library(matrix_core SHARED ${files})
target_include_directories(matrix_core PUBLIC ${PROJECT_SOURCE_DIR})
target_link_libraries(matrix_core PUBLIC nlohmann_json::nlohmann_json PRIVATE yaml-cpp::yaml-cpp matrix_wire)
# Where engine/CMakeLists.txt puts the engine
set(MATRIX_ENGINE_PROGRAM ${PROJECT_BINARY_DIR}/bin/matrix-engine CACHE INTERNAL "")
target_compile_definitions(matrix_core PRIVATE MATRIX_ENGINE_PROGRAM="${MATRIX_ENGINE_PROGRAM}"
  MATRIX_VERSION="${PROJECT_VERSION}")

add_library(matrix_geometry_lib SHARED ${geometry_files})
target_link_libraries(matrix_geometry_lib PUBLIC matrix_core PRIVATE Threads::Threads Eigen3::Eigen)

# Many .vtu files are packed. Without zlib they are refused with a clear message.
find_package(ZLIB)
if(ZLIB_FOUND)
  target_link_libraries(matrix_geometry_lib PRIVATE ZLIB::ZLIB)
  target_compile_definitions(matrix_geometry_lib PRIVATE MATRIX_ZLIB)
endif()
