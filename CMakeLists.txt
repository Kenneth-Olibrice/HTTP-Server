# CMakeList.txt : CMake project for Server, include source and define
# project specific logic here.
#
cmake_minimum_required (VERSION 3.10)

# Enable Hot Reload for MSVC compilers if supported.
if (POLICY CMP0141)
  cmake_policy(SET CMP0141 NEW)
  set(CMAKE_MSVC_DEBUG_INFORMATION_FORMAT "$<IF:$<AND:$<C_COMPILER_ID:MSVC>,$<CXX_COMPILER_ID:MSVC>>,$<$<CONFIG:Debug,RelWithDebInfo>:EditAndContinue>,$<$<CONFIG:Debug,RelWithDebInfo>:ProgramDatabase>>")
endif()

project ("Server")

find_package(Boost CONFIG REQUIRED COMPONENTS json)


# Add source to this project's executable.
add_executable (Server "include/HttpListener.h" "include/HttpMessage.h" "include/HttpRequest.h" "include/HttpResource.h" "include/HttpResponse.h" "include/HttpSocket.h" "include/ServerConfigs.h" "src/HttpListener.cpp" "src/HttpMessage.cpp" "src/HttpRequest.cpp" "src/HttpResource.cpp" "src/HttpResponse.cpp" "src/HttpServer.cpp" "src/HttpSocket.cpp" "src/ServerConfigs.cpp" "include/ThreadsafeQueue.h" "src/ThreadsafeQueue.cpp"  )
target_include_directories(Server PRIVATE ${PROJECT_SOURCE_DIR}/include)
target_link_libraries(Server PRIVATE Boost::json)


if (CMAKE_VERSION VERSION_GREATER 3.12)
  set_property(TARGET Server PROPERTY CXX_STANDARD 20)
endif()

# TODO: Add tests and install targets if needed.
