cmake_minimum_required(VERSION 3.16)
project(Sand)

set(CMAKE_CXX_STANDARD 17)

# GLFW
find_package(OpenGL REQUIRED)
add_subdirectory(external/glfw)

# GLAD
add_library(glad "external/glad/src/glad.c"
        src/Uniform.h)
target_include_directories(glad PUBLIC "external/glad/include")
include_directories(glm)

# Executable
add_executable(Sand src/main.cpp
        src/ShaderWindow.h)
target_link_libraries(Sand glfw glad OpenGL::GL)
target_include_directories(Sand PRIVATE external/glad/include)


