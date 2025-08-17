cmake_minimum_required(VERSION 3.20)
project(spx_clicker LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_subdirectory(external/imgui)
add_subdirectory(external/implot)
add_subdirectory(external/ibapi) # Your local wrapper/CMake for IB C++ client

add_executable(spx_clicker
  src/main.cpp
  src/ib_client.cpp src/ib_client.h
  src/engine.cpp src/engine.h
  src/order_manager.cpp src/order_manager.h
  src/gamma.h
)

target_include_directories(spx_clicker PRIVATE external/imgui external/implot external/ibapi/include)
target_link_libraries(spx_clicker PRIVATE imgui implot ibapi glfw3 GL pthread)
