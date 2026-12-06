cmake_minimum_required(VERSION 3.20)
project(frg CXX)

# An alternative to TestEngine.bat, for people who prefer CMake or
# want IDE integration. The scripts do not need this file.

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Vulkan headers are needed even for the pure-logic lessons, because some
# declarations use Vulkan types for handles and sizes. No Vulkan function is
# called until later lessons, so nothing links against the loader yet.
find_package(Vulkan REQUIRED OPTIONAL_COMPONENTS shaderc_combined)

add_library(frg INTERFACE)
target_include_directories(frg INTERFACE include)
target_link_libraries(frg INTERFACE Vulkan::Vulkan)

# Runtime GLSL compilation (Lesson 21) uses shaderc, which the Vulkan SDK ships. Prefer the SHARED
# library, as TestEngine does: the SDK's static "combined" one is built for Release and will not link
# into a Debug build.
# Without shaderc, everything else builds, and the one test that asks for the compiler says so.
find_path(SHADERC_INCLUDE shaderc/shaderc.hpp HINTS "$ENV{VULKAN_SDK}/include" "$ENV{VULKAN_SDK}/Include")
find_library(SHADERC_LIBRARY NAMES shaderc_shared shaderc HINTS "$ENV{VULKAN_SDK}/lib" "$ENV{VULKAN_SDK}/Lib")
if(SHADERC_INCLUDE AND SHADERC_LIBRARY)
    target_include_directories(frg INTERFACE "${SHADERC_INCLUDE}")
    target_link_libraries(frg INTERFACE "${SHADERC_LIBRARY}")
    target_compile_definitions(frg INTERFACE FRG_HAS_SHADERC=1)
elseif(TARGET Vulkan::shaderc_combined)
    target_link_libraries(frg INTERFACE Vulkan::shaderc_combined)
    target_compile_definitions(frg INTERFACE FRG_HAS_SHADERC=1)
else()
    message(STATUS "shaderc not found: GLSL cannot be compiled at runtime; .spv files still load")
endif()

# Your implementations. The scripts pick these up automatically; CMake needs to
# be told, so re-run cmake after adding a file here.
file(GLOB_RECURSE FRG_SOURCES CONFIGURE_DEPENDS src/*.cpp)   # src/<Module>/<Name>.cpp
if(FRG_SOURCES)
    add_library(frg_impl STATIC ${FRG_SOURCES})
    target_link_libraries(frg_impl PUBLIC frg)
endif()

enable_testing()
# Every test file, found by pattern — as TestEngine does — so no lesson's tests can be left out.
file(GLOB FRG_TEST_SOURCES CONFIGURE_DEPENDS tests/Test*.cpp)
add_executable(FrgTests ${FRG_TEST_SOURCES})   # TestMain, TestCraft, TestBonus and every lesson
target_include_directories(FrgTests PRIVATE third_party tests)
target_link_libraries(FrgTests PRIVATE frg)
if(FRG_SOURCES)
    target_link_libraries(FrgTests PRIVATE frg_impl)
endif()
add_test(NAME FrgTests COMMAND FrgTests)
