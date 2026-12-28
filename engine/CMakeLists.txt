file(GLOB_RECURSE files CONFIGURE_DEPENDS *.cpp)
set(program_files ${files})
set(of_program "/engine/(main|jobs/worker|service/.*)\\.cpp$")
list(FILTER files EXCLUDE REGEX ${of_program})
list(FILTER program_files INCLUDE REGEX ${of_program})

add_library(matrix_engine SHARED ${files})
target_link_libraries(matrix_engine PUBLIC matrix_geometry_lib)
target_compile_definitions(matrix_engine PRIVATE MATRIX_TOOLS_FOLDER="${PROJECT_SOURCE_DIR}/.tools")

# The program that core/links starts. It needs no Python.
cmake_path(GET MATRIX_ENGINE_PROGRAM PARENT_PATH folder)
add_executable(matrix-engine ${program_files})
target_link_libraries(matrix-engine PRIVATE matrix_adapters matrix_wire)
set_target_properties(matrix-engine PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${folder})
