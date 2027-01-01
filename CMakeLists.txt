cmake_minimum_required(VERSION 3.24)
project(WildFrontier VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(FetchContent)
set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
FetchContent_Declare(glfw
  GIT_REPOSITORY https://github.com/glfw/glfw.git
  GIT_TAG 3.4
  GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(glfw)

FetchContent_Declare(glad
  GIT_REPOSITORY https://github.com/Dav1dde/glad.git
  GIT_TAG v0.1.36
  GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(glad)

find_package(OpenGL REQUIRED)

add_executable(WildFrontier
  src/main.cpp
  src/renderer.cpp
  src/world.cpp
  src/camera.cpp
)
target_include_directories(WildFrontier PRIVATE include)
target_link_libraries(WildFrontier PRIVATE glfw glad OpenGL::GL)
target_compile_definitions(WildFrontier PRIVATE GLFW_INCLUDE_NONE)

if(MSVC)
  target_compile_options(WildFrontier PRIVATE /W4 /permissive-)
else()
  target_compile_options(WildFrontier PRIVATE -Wall -Wextra -Wpedantic)
endif()
