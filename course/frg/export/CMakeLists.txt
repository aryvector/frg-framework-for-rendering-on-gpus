cmake_minimum_required(VERSION 3.20)
project(FRG CXX C)

# FRG, exported from the course: the library (frg/), the third-party code it needs (third_party/) and example apps
# (apps/<name>/, each with its own CMakeLists.txt). build.bat builds it all and installs the library into install/;
# README.md says how to start an app of your own.
#
# frg/CMakeLists.txt makes the library: frg (the headers, glm, stb_image.h, Vulkan, shaderc) and frg_impl (frg/src),
# with GLFW for window support, an install step and the package that find_package(frg) reads.

set(FRG_THIRD_PARTY "${CMAKE_CURRENT_SOURCE_DIR}/third_party" CACHE PATH "The folder that holds glm/ and stb_image.h")
set(FRG_GLFW_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party/glfw" CACHE PATH "GLFW's source")
set(FRG_WITH_GLFW ON CACHE BOOL "Window support (--window)")
set(FRG_BUILD_TESTS OFF CACHE BOOL "The course's tests are not in an export")
add_subdirectory(frg)

file(GLOB FRG_APP_DIRS LIST_DIRECTORIES true "${CMAKE_CURRENT_SOURCE_DIR}/apps/*")
foreach(dir IN LISTS FRG_APP_DIRS)
    if(EXISTS "${dir}/CMakeLists.txt")
        add_subdirectory("${dir}")
    endif()
endforeach()
