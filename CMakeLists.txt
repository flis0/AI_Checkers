cmake_minimum_required(VERSION 3.14)
project(CheckersImGui)
set(CMAKE_CXX_STANDARD 17)

include(FetchContent)
FetchContent_Declare(
  glfw
  GIT_REPOSITORY https://github.com/glfw/glfw.git
  GIT_TAG latest
)
FetchContent_MakeAvailable(glfw)

file(GLOB SRC_FILES
    *.cpp
    imgui/*.cpp
    imgui/backends/*.cpp
)

add_executable(Checkers ${SRC_FILES})
target_include_directories(Checkers PRIVATE . imgui imgui/backends ${glfw_SOURCE_DIR}/include)
target_link_libraries(Checkers PRIVATE glfw opengl32)