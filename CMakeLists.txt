cmake_minimum_required(VERSION 3.10)
project(Airline3000)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Find Packages
find_package(OpenGL REQUIRED)
find_package(GLUT REQUIRED)
find_package(GLEW REQUIRED)
find_package(JPEG REQUIRED)

# Include Directories
include_directories(
    ${OPENGL_INCLUDE_DIR}
    ${GLUT_INCLUDE_DIR}
    ${GLEW_INCLUDE_DIRS}
    ${JPEG_INCLUDE_DIR}
    src/core
    src/game
)

# Source Files
file(GLOB_RECURSE SOURCES "src/*.cpp" "src/*.c")

# Executable
add_executable(Airline3000 ${SOURCES})

# Link Libraries
target_link_libraries(Airline3000
    ${OPENGL_LIBRARIES}
    ${GLUT_LIBRARIES}
    ${GLEW_LIBRARIES}
    ${JPEG_LIBRARIES}
)
