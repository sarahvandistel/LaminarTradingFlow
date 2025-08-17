cmake_minimum_required(VERSION 3.20)
project(spx_clicker LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_subdirectory(external/imgui)
add_subdirectory(external/implot)

add_executable(spx_clicker
  src/main.cpp
  src/ib_client.cpp
  src/engine.cpp
)

target_include_directories(spx_clicker PRIVATE
  external/imgui
  external/implot
  ${CMAKE_SOURCE_DIR}/ib_client
)

target_link_libraries(spx_clicker PRIVATE imgui implot glfw GL pthread)
