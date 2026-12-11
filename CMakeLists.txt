cmake_minimum_required(VERSION 3.24)
project(VoxelEngine VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(FetchContent)

find_package(OpenGL REQUIRED)

# GLFW
set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(GLFW_INSTALL OFF CACHE BOOL "" FORCE)
FetchContent_Declare(
    glfw
    GIT_REPOSITORY https://github.com/glfw/glfw.git
    GIT_TAG 3.4
    GIT_SHALLOW TRUE
    FIND_PACKAGE_ARGS NAMES glfw3
)

# GLM
set(GLM_BUILD_TESTS OFF CACHE BOOL "" FORCE)
FetchContent_Declare(
    glm
    GIT_REPOSITORY https://github.com/g-truc/glm.git
    GIT_TAG 1.0.1
    GIT_SHALLOW TRUE
    FIND_PACKAGE_ARGS NAMES glm
)

FetchContent_MakeAvailable(glfw glm)

# Third-party bundled libraries (compiled separately without strict project warnings)
add_library(glad STATIC
    third_party/glad/src/glad.c
)
target_include_directories(glad SYSTEM PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/third_party/glad/include
)

add_library(stb_image STATIC
    third_party/stb/stb_image.cpp
)
target_include_directories(stb_image SYSTEM PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/third_party/stb
)

add_library(simplex_noise STATIC
    third_party/simplex_noise/Perlin.cpp
)
target_include_directories(simplex_noise SYSTEM PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/third_party/simplex_noise
)

# Main executable
add_executable(VoxelEngine
    src/main.cpp
    src/application.h
    src/application.cpp
    src/input.h
    src/input.cpp
    src/renderer.h
    src/renderer.cpp
    src/camera.h
    src/camera.cpp
    src/chunk.h
    src/chunk.cpp
    src/shader.h
    src/shader.cpp
    src/texture.h
    src/texture.cpp
    src/textureDictionary.h
    src/textureDictionary.cpp
    src/smartmap.h
    src/timer.h
    src/WaterRender.h
    src/WaterRender.cpp
)

target_include_directories(VoxelEngine PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(VoxelEngine PRIVATE
    glad
    stb_image
    simplex_noise
    glfw
    glm::glm
    OpenGL::GL
)

if(MSVC)
    target_compile_options(VoxelEngine PRIVATE /W4 /permissive- /utf-8)
else()
    target_compile_options(VoxelEngine PRIVATE -Wall -Wextra -Wpedantic)
endif()

# Copy shaders and assets next to the executable after each build
add_custom_command(TARGET VoxelEngine POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory_if_different
        "${CMAKE_CURRENT_SOURCE_DIR}/shaders"
        "$<TARGET_FILE_DIR:VoxelEngine>/shaders"
    COMMAND ${CMAKE_COMMAND} -E copy_directory_if_different
        "${CMAKE_CURRENT_SOURCE_DIR}/assets"
        "$<TARGET_FILE_DIR:VoxelEngine>/assets"
    COMMENT "Copying shaders and assets to output directory"
)

set_target_properties(VoxelEngine PROPERTIES
    VS_DEBUGGER_WORKING_DIRECTORY "$<TARGET_FILE_DIR:VoxelEngine>"
)
set_property(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR} PROPERTY VS_STARTUP_PROJECT VoxelEngine)
