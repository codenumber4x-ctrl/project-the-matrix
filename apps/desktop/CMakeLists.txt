# The window, see docs/modules/desktop.md. ParaView asks for a C compiler and for Protobuf before itself.
enable_language(C)
find_package(Protobuf CONFIG REQUIRED)
find_package(ParaView 6.2 REQUIRED COMPONENTS pqApplicationComponents pqPython RemotingViews)
find_package(Qt6 6.12 REQUIRED COMPONENTS Widgets Svg)

file(GLOB_RECURSE files CONFIGURE_DEPENDS *.cpp *.hpp)
list(FILTER files EXCLUDE REGEX "/main\\.cpp$")
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

# Everything but main, so that the tests can use it.
add_library(matrix_desktop STATIC ${files} window.qrc)
target_link_libraries(matrix_desktop PUBLIC matrix_core matrix_geometry_lib Qt6::Widgets ParaView::RemotingViews
  ParaView::pqApplicationComponents ParaView::pqPython VTK::GUISupportQt VTK::InteractionStyle VTK::InteractionWidgets
  VTK::FiltersCore VTK::RenderingOpenGL2)

add_executable(matrix-window main.cpp)
target_link_libraries(matrix-window PRIVATE matrix_desktop matrix_adapters Qt6::Svg)

if(NOT EXISTS ${PROJECT_SOURCE_DIR}/core/commands/session.cpp)
  # Until core has its session, the window works on the one in memory of the tests.
  file(GLOB stand_in ${PROJECT_SOURCE_DIR}/tests/window/stand_in_*.cpp)
  add_library(matrix_stand_in SHARED ${stand_in})
  target_link_libraries(matrix_stand_in PUBLIC matrix_core)
  target_link_libraries(matrix_desktop PUBLIC matrix_stand_in)
endif()
