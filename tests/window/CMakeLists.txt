# Tests of the window, with Qt Test. They need a screen, and Xvfb gives one where there is none.
find_package(Qt6 6.12 REQUIRED COMPONENTS Test)
find_program(XVFB_RUN xvfb-run REQUIRED)
set(CMAKE_AUTOMOC ON)

foreach(name parts window runs swap setup flow render speed)
  set(program matrix_tests_window_${name})
  add_executable(${program} test_${name}.cpp test_commands.cpp)
  target_link_libraries(${program} PRIVATE matrix_desktop matrix_adapters Qt6::Test)
  target_compile_definitions(${program} PRIVATE MATRIX_SOURCE_FOLDER="${PROJECT_SOURCE_DIR}"
    MATRIX_WINDOW_PROGRAM="$<TARGET_FILE:matrix-window>")
  add_dependencies(${program} matrix-window matrix-engine _core)
  add_test(NAME "window: ${name}"
    COMMAND ${XVFB_RUN} -a -s "-screen 0 2600x1500x24" $<TARGET_FILE:${program}>
    WORKING_DIRECTORY ${PROJECT_SOURCE_DIR})
  set_tests_properties("window: ${name}" PROPERTIES TIMEOUT 600 LABELS window)
endforeach()
# Types the lines of a file in the Python panel, for tests/integration/ways.py.
add_executable(matrix_tests_window_console run_console.cpp)
target_link_libraries(matrix_tests_window_console PRIVATE matrix_desktop matrix_adapters)
add_dependencies(matrix_tests_window_console _core)
set_property(TEST "integration: python test_same_everywhere" DIRECTORY ${PROJECT_SOURCE_DIR}/tests
  APPEND PROPERTY ENVIRONMENT "MATRIX_CONSOLE_PROGRAM=$<TARGET_FILE:matrix_tests_window_console>")
set_property(TEST "integration: python test_same_everywhere" DIRECTORY ${PROJECT_SOURCE_DIR}/tests
  APPEND PROPERTY LABELS window)
set_property(TEST "integration: python test_setup_everywhere" DIRECTORY ${PROJECT_SOURCE_DIR}/tests
  APPEND PROPERTY ENVIRONMENT "MATRIX_CONSOLE_PROGRAM=$<TARGET_FILE:matrix_tests_window_console>")
set_property(TEST "integration: python test_setup_everywhere" DIRECTORY ${PROJECT_SOURCE_DIR}/tests
  APPEND PROPERTY LABELS window)
set_tests_properties("window: setup" PROPERTIES LABELS "window;febio;ftetwild;engine")
set_tests_properties("window: render" PROPERTIES DISABLED ${without_mitsuba})
set_tests_properties("window: speed" PROPERTIES LABELS "window;performance" RUN_SERIAL TRUE)
set_tests_properties("window: runs" PROPERTIES LABELS "window;febio;ftetwild;engine")
set_tests_properties("window: swap" PROPERTIES LABELS "window;engine")
set_tests_properties("window: flow" PROPERTIES LABELS "window;engine;openfoam" DISABLED ${without_openfoam})
target_link_options(matrix_tests_window_swap PRIVATE "LINKER:--no-as-needed")
target_link_libraries(matrix_tests_window_swap PRIVATE matrix_stand_in)
target_compile_definitions(matrix_tests_window_swap PRIVATE MATRIX_STAND_IN="$<TARGET_FILE:matrix_stand_in>")
