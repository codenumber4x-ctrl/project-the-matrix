file(GLOB_RECURSE files CONFIGURE_DEPENDS *.cpp)
list(FILTER files EXCLUDE REGEX "/opencascade/(read_cad|write_cad|worker_main)\\.cpp$")
list(FILTER files EXCLUDE REGEX "/contract/(job_tool|solver|mesher|tool_settings)\\.cpp$")  # see engine
add_library(matrix_adapters SHARED ${files})
target_link_libraries(matrix_adapters PUBLIC matrix_geometry_lib matrix_engine)
add_subdirectory(opencascade)
add_dependencies(matrix_adapters matrix-geometry)
# Where the scripts for ParaView and the labels of the catalogue are, and the tools that we built
target_compile_definitions(matrix_adapters PRIVATE MATRIX_ADAPTERS_FOLDER="${CMAKE_CURRENT_SOURCE_DIR}"
  MATRIX_TOOLS_FOLDER="${PROJECT_SOURCE_DIR}/.tools")
