# The language between the engine and those who use it. Its C++ code is made here.
find_package(gRPC CONFIG REQUIRED)

set(proto ${PROJECT_SOURCE_DIR}/engine/proto)
set(out ${CMAKE_CURRENT_BINARY_DIR}/wire)
file(MAKE_DIRECTORY ${out})
add_custom_command(
  OUTPUT ${out}/matrix/wire/engine.pb.cc ${out}/matrix/wire/engine.grpc.pb.cc
         ${out}/matrix/wire/engine.pb.h ${out}/matrix/wire/engine.grpc.pb.h
  COMMAND protobuf::protoc -Imatrix/wire=${proto} --plugin=protoc-gen-grpc=$<TARGET_FILE:gRPC::grpc_cpp_plugin>
          --cpp_out=${out} --grpc_out=${out} matrix/wire/engine.proto
  DEPENDS ${proto}/engine.proto
  VERBATIM)

# Our warnings are for our own code, not for made code.
set_directory_properties(PROPERTIES COMPILE_OPTIONS "")
add_library(matrix_wire SHARED ${out}/matrix/wire/engine.pb.cc ${out}/matrix/wire/engine.grpc.pb.cc)
target_include_directories(matrix_wire SYSTEM PUBLIC ${out})
target_link_libraries(matrix_wire PUBLIC gRPC::grpc++)
# The packaged libraries of gRPC lack the functions that its headers call without this.
target_compile_definitions(matrix_wire PUBLIC NDEBUG)
