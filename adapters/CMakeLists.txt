add_library(matrix_adapters STATIC
  ftetwild/run.cpp
  febio/write_feb.cpp
  febio/run.cpp)
target_link_libraries(matrix_adapters PUBLIC matrix_geometry_lib matrix_engine)
