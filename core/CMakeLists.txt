add_library(matrix_core STATIC
  units/parse.cpp
  files/atomic_write.cpp
  files/scratch.cpp)
target_include_directories(matrix_core PUBLIC ${PROJECT_SOURCE_DIR})

find_package(Eigen3 REQUIRED)
add_library(matrix_geometry_lib STATIC
  geometry/import/surface.cpp
  geometry/repair/find.cpp
  geometry/repair/measure.cpp
  geometry/mesh/quality.cpp
  geometry/mesh/store.cpp
  geometry/mesh/select.cpp
  geometry/mesh/fibres.cpp
  geometry/single_file.cpp)
target_link_libraries(matrix_geometry_lib PUBLIC matrix_core PRIVATE Threads::Threads Eigen3::Eigen)
