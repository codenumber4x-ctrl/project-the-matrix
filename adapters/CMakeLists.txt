file(GLOB_RECURSE files CONFIGURE_DEPENDS *.cpp)
add_library(matrix_adapters SHARED ${files})
target_link_libraries(matrix_adapters PUBLIC matrix_geometry_lib matrix_engine)
# Where the scripts for ParaView and the labels of the catalogue are, and the tools that we built
target_compile_definitions(matrix_adapters PRIVATE MATRIX_ADAPTERS_FOLDER="${CMAKE_CURRENT_SOURCE_DIR}"
  MATRIX_TOOLS_FOLDER="${PROJECT_SOURCE_DIR}/.tools")
