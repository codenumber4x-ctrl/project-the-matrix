file(GLOB_RECURSE files CONFIGURE_DEPENDS *.cpp)
add_library(matrix_adapters SHARED ${files})
target_link_libraries(matrix_adapters PUBLIC matrix_geometry_lib matrix_engine)
