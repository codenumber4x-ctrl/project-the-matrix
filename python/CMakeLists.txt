# The Python package lands in build/<preset>/python/matrix, so PYTHONPATH=build/<preset>/python is enough.
find_package(Python 3.13 REQUIRED COMPONENTS Interpreter Development.Module)
execute_process(COMMAND ${Python_EXECUTABLE} -m nanobind --cmake_dir
  OUTPUT_VARIABLE nanobind_ROOT OUTPUT_STRIP_TRAILING_WHITESPACE COMMAND_ERROR_IS_FATAL ANY)
find_package(nanobind CONFIG REQUIRED)

# Our warnings are for our own code, not for nanobind's.
get_directory_property(our_options COMPILE_OPTIONS)
set_directory_properties(PROPERTIES COMPILE_OPTIONS "")
file(GLOB bindings CONFIGURE_DEPENDS bindings/*.cpp)
nanobind_add_module(_core ${bindings})
target_compile_options(_core PRIVATE ${our_options})
target_compile_definitions(_core PRIVATE MATRIX_VERSION="${PROJECT_VERSION}")
target_link_libraries(_core PRIVATE matrix_adapters)

set(package ${CMAKE_CURRENT_BINARY_DIR}/matrix)
file(MAKE_DIRECTORY ${package})
set_target_properties(_core PROPERTIES LIBRARY_OUTPUT_DIRECTORY ${package})

add_dependencies(_core matrix-engine)  # which it starts
# Folders of earlier versions
file(REMOVE_RECURSE ${package}/engine ${package}/manager ${package}/wire)

# Links, not copies, so a changed script works at once.
file(GLOB scripts CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/matrix/*.py)
foreach(script ${scripts})
  get_filename_component(name ${script} NAME)
  file(CREATE_LINK ${script} ${package}/${name} SYMBOLIC)
endforeach()
file(CREATE_LINK ${PROJECT_SOURCE_DIR}/devices ${package}/devices SYMBOLIC)
file(CREATE_LINK ${PROJECT_SOURCE_DIR}/apps/cli ${package}/cli SYMBOLIC)
