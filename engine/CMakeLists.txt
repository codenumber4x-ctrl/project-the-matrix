add_library(matrix_engine STATIC process/process.cpp)
target_link_libraries(matrix_engine PUBLIC matrix_core)
target_compile_definitions(matrix_engine PRIVATE MATRIX_TOOLS_FOLDER="${PROJECT_SOURCE_DIR}/.tools")
