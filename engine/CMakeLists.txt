file(GLOB_RECURSE files CONFIGURE_DEPENDS *.cpp)
add_library(matrix_engine SHARED ${files})
target_link_libraries(matrix_engine PUBLIC matrix_geometry_lib)
target_compile_definitions(matrix_engine PRIVATE MATRIX_TOOLS_FOLDER="${PROJECT_SOURCE_DIR}/.tools")
