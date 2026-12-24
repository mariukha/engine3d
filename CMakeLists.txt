cmake_minimum_required(VERSION 3.16)
project(engine3d CXX C)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
endif()

include(FetchContent)

find_package(glm QUIET CONFIG)
if(NOT TARGET glm::glm)
  message(STATUS "GLM not found, downloading it")
  FetchContent_Declare(glm GIT_REPOSITORY https://github.com/g-truc/glm.git GIT_TAG 1.0.1)
  FetchContent_MakeAvailable(glm)
endif()

find_package(glfw3 QUIET CONFIG)
if(NOT TARGET glfw)
  message(STATUS "GLFW not found, downloading it")
  set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
  set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
  set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
  FetchContent_Declare(glfw GIT_REPOSITORY https://github.com/glfw/glfw.git GIT_TAG 3.4)
  FetchContent_MakeAvailable(glfw)
endif()

set(THIRD_PARTY ${CMAKE_CURRENT_SOURCE_DIR}/third_party)
if(MSVC)
  set(WARNINGS /W3)
else()
  set(WARNINGS -Wall -Wextra)
endif()

# Models, scenes and physics. Needs no window, so the tests can use it anywhere.
add_library(engine_core STATIC
  src/core/Collision.cpp
  src/core/ModelData.cpp
  src/core/ModelLoader.cpp
  src/core/Physics.cpp
  src/core/Primitives.cpp
  src/core/Scene.cpp
  src/core/Simulation.cpp
  src/core/Water.cpp
  src/core/third_party.cpp)
target_include_directories(engine_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_include_directories(engine_core SYSTEM PRIVATE
  ${THIRD_PARTY}/cgltf ${THIRD_PARTY}/stb ${THIRD_PARTY}/nlohmann)
target_compile_definitions(engine_core PUBLIC
  ENGINE_ASSETS_DIR="${CMAKE_CURRENT_SOURCE_DIR}/assets" GLM_ENABLE_EXPERIMENTAL)
target_link_libraries(engine_core PUBLIC glm::glm)

add_library(third_party STATIC
  ${THIRD_PARTY}/glad/src/gl.c
  ${THIRD_PARTY}/miniaudio/miniaudio.c
  ${THIRD_PARTY}/imgui/imgui.cpp
  ${THIRD_PARTY}/imgui/imgui_draw.cpp
  ${THIRD_PARTY}/imgui/imgui_tables.cpp
  ${THIRD_PARTY}/imgui/imgui_widgets.cpp
  ${THIRD_PARTY}/imgui/imgui_impl_glfw.cpp
  ${THIRD_PARTY}/imgui/imgui_impl_opengl3.cpp)
target_include_directories(third_party SYSTEM PUBLIC
  ${THIRD_PARTY}/glad/include ${THIRD_PARTY}/imgui ${THIRD_PARTY}/miniaudio)
find_package(Threads REQUIRED)
target_link_libraries(third_party PUBLIC glfw Threads::Threads ${CMAKE_DL_LIBS})
if(UNIX)
  target_link_libraries(third_party PUBLIC m)
endif()

add_library(engine STATIC
  src/audio/Audio.cpp
  src/render/Assets.cpp
  src/render/Picking.cpp
  src/render/Renderer.cpp
  src/render/Shader.cpp
  src/render/Window.cpp)
target_link_libraries(engine PUBLIC engine_core third_party)

# Everything below belongs to this repository. A project that uses the engine gets only the library.
if(NOT CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_SOURCE_DIR)
  add_executable(editor src/editor/main.cpp src/editor/Editor.cpp src/editor/Gizmo.cpp
                      src/editor/Thumbnails.cpp)
  target_link_libraries(editor PRIVATE engine)
  return()
endif()

add_executable(marble src/game/main.cpp src/game/MarbleLevel.cpp)
target_link_libraries(marble PRIVATE engine)

add_executable(editor src/editor/main.cpp src/editor/Editor.cpp src/editor/Gizmo.cpp
                      src/editor/Thumbnails.cpp)
target_link_libraries(editor PRIVATE engine)

enable_testing()
add_executable(tests
  tests/main.cpp
  tests/test_game.cpp
  tests/test_models.cpp
  tests/test_physics.cpp
  tests/test_scene.cpp
  src/game/MarbleLevel.cpp)
target_include_directories(tests SYSTEM PRIVATE ${THIRD_PARTY}/doctest)
target_link_libraries(tests PRIVATE engine_core)
add_test(NAME tests COMMAND tests)

foreach(target engine_core engine marble editor tests)
  target_compile_options(${target} PRIVATE ${WARNINGS})
endforeach()
