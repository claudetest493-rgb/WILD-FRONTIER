cmake_minimum_required(VERSION 3.22.1)
project(WildFrontier VERSION 0.2.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(FetchContent)
FetchContent_Declare(glm GIT_REPOSITORY https://github.com/g-truc/glm.git GIT_TAG 1.0.1 GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(glm)

set(WF_GAME_SOURCES
  src/renderer.cpp
  src/world.cpp
  src/camera.cpp
  src/player.cpp
  src/matchmaking.cpp
  src/network.cpp
)

if(ANDROID)
  set(NATIVE_APP_GLUE ${CMAKE_ANDROID_NDK}/sources/android/native_app_glue)
  add_library(native_app_glue STATIC ${NATIVE_APP_GLUE}/android_native_app_glue.c)
  target_include_directories(native_app_glue PUBLIC ${NATIVE_APP_GLUE})
  add_library(WildFrontier SHARED src/android_main.cpp ${WF_GAME_SOURCES})
  target_include_directories(WildFrontier PRIVATE include)
  target_compile_definitions(WildFrontier PRIVATE __ANDROID__ GLM_FORCE_RADIANS)
  target_link_libraries(WildFrontier PRIVATE glm::glm native_app_glue android log EGL GLESv3)
  set_target_properties(WildFrontier PROPERTIES OUTPUT_NAME "WildFrontier")
else()
  set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
  set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
  set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
  FetchContent_Declare(glfw GIT_REPOSITORY https://github.com/glfw/glfw.git GIT_TAG 3.4 GIT_SHALLOW TRUE)
  FetchContent_MakeAvailable(glfw)

  FetchContent_Declare(glad GIT_REPOSITORY https://github.com/Dav1dde/glad.git GIT_TAG v2.0.8 GIT_SHALLOW TRUE SOURCE_SUBDIR cmake)
  FetchContent_MakeAvailable(glad)
  glad_add_library(glad_gl_core_33 REPRODUCIBLE API gl:core=3.3)
  find_package(OpenGL REQUIRED)

  add_executable(WildFrontier src/main.cpp ${WF_GAME_SOURCES})
  target_include_directories(WildFrontier PRIVATE include)
  target_link_libraries(WildFrontier PRIVATE glfw glad_gl_core_33 glm::glm OpenGL::GL)
  target_compile_definitions(WildFrontier PRIVATE GLFW_INCLUDE_NONE)
  add_executable(WildFrontierServer src/server_main.cpp)
  if(WIN32)
    target_link_libraries(WildFrontier PRIVATE ws2_32)
    target_link_libraries(WildFrontierServer PRIVATE ws2_32)
  endif()

  include(CTest)
  if(BUILD_TESTING)
    add_executable(matchmaking_tests tests/matchmaking_tests.cpp src/matchmaking.cpp)
    target_include_directories(matchmaking_tests PRIVATE include)
    add_test(NAME matchmaking_capacity COMMAND matchmaking_tests)
    find_package(Python3 COMPONENTS Interpreter REQUIRED)
    add_test(NAME udp_server_integration COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tests/network_integration.py $<TARGET_FILE:WildFrontierServer>)
  endif()
endif()

if(MSVC)
  target_compile_options(WildFrontier PRIVATE /W4 /permissive-)
else()
  target_compile_options(WildFrontier PRIVATE -Wall -Wextra -Wpedantic)
  if(NOT ANDROID)
    target_compile_options(WildFrontierServer PRIVATE -Wall -Wextra -Wpedantic)
  endif()
endif()
