cmake_minimum_required(VERSION 3.16)
project(engine3d CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)

find_package(OpenGL REQUIRED)

find_package(glfw3 QUIET CONFIG)
if(NOT glfw3_FOUND)
  message(STATUS "GLFW3 not found, fetching from GitHub...")
  FetchContent_Declare(
    glfw
    GIT_REPOSITORY https://github.com/glfw/glfw.git
    GIT_TAG 3.3.8
  )
  set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
  set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
  set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
  FetchContent_MakeAvailable(glfw)
endif()

find_package(glm QUIET CONFIG)
if(NOT glm_FOUND)
  message(STATUS "GLM not found, fetching from GitHub...")
  FetchContent_Declare(
    glm
    GIT_REPOSITORY https://github.com/g-truc/glm.git
    GIT_TAG 0.9.9.8
  )
  FetchContent_MakeAvailable(glm)
endif()


add_executable(engine3d
    src/main.cpp
    src/Engine.cpp
    src/ShapeRenderer.cpp
    src/Cube.cpp
    src/Pyramid.cpp
    src/Camera.cpp
    src/Sphere.cpp
    src/Cylinder.cpp
    src/Point.cpp
    src/BitmapHandler.cpp
)

target_include_directories(engine3d PRIVATE 
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)
target_compile_definitions(engine3d PRIVATE ASSETS_DIR="${CMAKE_CURRENT_SOURCE_DIR}/assets")

if(APPLE)
    target_compile_definitions(engine3d PRIVATE GL_SILENCE_DEPRECATION)
endif()

target_link_libraries(engine3d PRIVATE 
    OpenGL::GL
    OpenGL::GLU
    glfw
    glm::glm
)