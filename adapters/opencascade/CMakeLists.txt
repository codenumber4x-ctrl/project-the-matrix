# Open CASCADE is only linked to a program of its own, so a crash in it cannot end ours, and starting ours
# does not load it.
find_package(OpenCASCADE 8.0.2 CONFIG REQUIRED)
add_library(matrix_opencascade STATIC read_cad.cpp write_cad.cpp)
target_include_directories(matrix_opencascade SYSTEM PRIVATE ${OpenCASCADE_INCLUDE_DIR})
target_link_libraries(matrix_opencascade PUBLIC matrix_geometry_lib
  PRIVATE TKDESTEP TKDEIGES TKXCAF TKLCAF TKCAF TKCDF TKXSBase TKMesh TKShHealing TKTopAlgo TKGeomAlgo TKBRep
  TKGeomBase TKG3d TKG2d TKMath TKernel)

add_executable(matrix-geometry worker_main.cpp)
target_link_libraries(matrix-geometry PRIVATE matrix_opencascade)
set_target_properties(matrix-geometry PROPERTIES RUNTIME_OUTPUT_DIRECTORY $<TARGET_FILE_DIR:matrix_adapters>)
