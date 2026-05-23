cmake_minimum_required(VERSION 3.20)
project(voxel_engine)

set(CMAKE_CXX_STANDARD 17)

find_package(glfw3 REQUIRED)
find_package(glad  REQUIRED)
find_package(glm   REQUIRED)

add_executable(voxel_engine
    src/main.cpp
    src/stb_image.cpp
)

target_link_libraries(voxel_engine PRIVATE
    glfw
    glad::glad
    glm::glm
)

# Copy the shaders folder next to the executable after every build.
# This means main.cpp can load them with simple relative paths like
# "shaders/compute.glsl" regardless of where the build folder is.
add_custom_command(TARGET voxel_engine POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_SOURCE_DIR}/src/shaders
        $<TARGET_FILE_DIR:voxel_engine>/shaders
    COMMENT "Copying shaders to build directory"
)
