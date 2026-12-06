cmake_minimum_required(VERSION 3.20)
project(shadertool C CXX)       # C: GLFW, when the bundled copy is built

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Vulkan REQUIRED)
# GLFW, for the live preview window. An installed copy is used when there is one (vcpkg);
# otherwise the copy in third_party/glfw is built: Windows has no system GLFW.
option(SHADERTOOL_BUNDLED_GLFW "Build the bundled GLFW even when one is installed" OFF)
if(NOT SHADERTOOL_BUNDLED_GLFW)
    find_package(glfw3 3.3 QUIET)
endif()
if(NOT glfw3_FOUND)
    message(STATUS "Building the GLFW in third_party/glfw")
    set(GLFW_BUILD_DOCS     OFF CACHE BOOL "" FORCE)
    set(GLFW_BUILD_TESTS    OFF CACHE BOOL "" FORCE)
    set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    set(GLFW_INSTALL        OFF CACHE BOOL "" FORCE)
    add_subdirectory(third_party/glfw EXCLUDE_FROM_ALL)
endif()

add_executable(shadertool src/main.cpp src/shadertool.cpp src/ShaderCheck.cpp)
target_include_directories(shadertool PRIVATE third_party)
target_link_libraries(shadertool PRIVATE Vulkan::Vulkan glfw)

if(NOT MSVC)
    target_compile_options(shadertool PRIVATE
        -Wall -Wextra -Wno-missing-field-initializers)
endif()

# shadertool shells out to glslangValidator and spirv-val at runtime.
# Both ship with the Vulkan SDK. Warn early if they are not on PATH.
find_program(GLSLANG glslangValidator)
if(NOT GLSLANG)
    message(WARNING "glslangValidator not found on PATH; shadertool cannot compile shaders")
endif()
