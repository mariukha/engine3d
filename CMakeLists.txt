cmake_minimum_required(VERSION 3.16)
project(engine3d CXX)
set(CMAKE_CXX_STANDARD 17)

find_package(OpenGL REQUIRED)
find_package(glfw3 REQUIRED)
find_package(glm REQUIRED)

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

target_compile_definitions(engine3d PRIVATE GL_SILENCE_DEPRECATION)

target_link_libraries(engine3d PRIVATE 
    OpenGL::GL 
    glfw
    glm::glm
)
