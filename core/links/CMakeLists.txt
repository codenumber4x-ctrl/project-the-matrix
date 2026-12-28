# The language between the window and the engine. Its C++ and Python code is made here, from one file.
find_package(gRPC CONFIG REQUIRED)
find_package(Python 3.13 REQUIRED COMPONENTS Interpreter)

set(proto ${PROJECT_SOURCE_DIR}/engine/proto)
set(out ${CMAKE_CURRENT_BINARY_DIR}/wire)
set(python_out ${PROJECT_BINARY_DIR}/python)
file(MAKE_DIRECTORY ${out} ${python_out})
add_custom_command(
  OUTPUT ${out}/matrix/wire/engine.pb.cc ${out}/matrix/wire/engine.grpc.pb.cc
         ${out}/matrix/wire/engine.pb.h ${out}/matrix/wire/engine.grpc.pb.h
         ${python_out}/matrix/wire/engine_pb2.py ${python_out}/matrix/wire/engine_pb2_grpc.py
  COMMAND protobuf::protoc -Imatrix/wire=${proto} --plugin=protoc-gen-grpc=$<TARGET_FILE:gRPC::grpc_cpp_plugin>
          --cpp_out=${out} --grpc_out=${out} matrix/wire/engine.proto
  COMMAND ${Python_EXECUTABLE} -m grpc_tools.protoc -Imatrix/wire=${proto}
          --python_out=${python_out} --grpc_python_out=${python_out} matrix/wire/engine.proto
  DEPENDS ${proto}/engine.proto
  VERBATIM)

# Our warnings are for our own code, not for made code.
set_directory_properties(PROPERTIES COMPILE_OPTIONS "")
add_library(matrix_wire OBJECT ${out}/matrix/wire/engine.pb.cc ${out}/matrix/wire/engine.grpc.pb.cc)
set_target_properties(matrix_wire PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_include_directories(matrix_wire SYSTEM PUBLIC ${out})
target_link_libraries(matrix_wire PUBLIC gRPC::grpc++)
# The packaged libraries of gRPC lack the functions that its headers call without this.
target_compile_definitions(matrix_wire PUBLIC NDEBUG)
