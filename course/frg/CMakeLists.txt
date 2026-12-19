cmake_minimum_required(VERSION 3.20)
project(frg CXX C)

# Two uses.
# In the course: an alternative to TestEngine.bat, for people who prefer CMake or want IDE integration. The scripts do
# not need this file, and with its defaults it builds what TestEngine.bat builds: no window support, and FrgTests.
# After the course: the library of an export (FRG Hub's Export), with window support, built and installed so that
# another project finds it with find_package(frg) and makes an app with frg_add_app (cmake/FrgApp.cmake).

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(FRG_BUILD_TESTS "Build FrgTests, the course's tests (only where tests/ is)" ON)
option(FRG_WITH_GLFW "Window support (--window): GLFW 3.4, built from its source" OFF)
set(FRG_THIRD_PARTY "${CMAKE_CURRENT_SOURCE_DIR}/third_party" CACHE PATH "The folder that holds glm/ and stb_image.h")
set(FRG_GLFW_DIR "" CACHE PATH "GLFW's source; empty: <FRG_THIRD_PARTY>/glfw, else the course's shadertool/third_party/glfw")

# Vulkan headers are needed even for the pure-logic lessons, because some
# declarations use Vulkan types for handles and sizes. No Vulkan function is
# called until later lessons, so nothing links against the loader yet.
find_package(Vulkan REQUIRED OPTIONAL_COMPONENTS shaderc_combined)

# The headers, and what they include: glm and stb_image.h (Common/Maths.hpp, Colour.hpp, Vertices.hpp, Png.hpp).
add_library(frg INTERFACE)
target_include_directories(frg INTERFACE "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>"
                                         "$<BUILD_INTERFACE:${FRG_THIRD_PARTY}>" "$<INSTALL_INTERFACE:include>")
target_link_libraries(frg INTERFACE Vulkan::Vulkan)
target_compile_features(frg INTERFACE cxx_std_20)      # every user of the headers: an app, frg_impl, the tests
if(MSVC)
    # As TestEngine.bat builds: big files, no C4996 for getenv and the like (MSVC advises _dupenv_s, not standard C++).
    target_compile_options(frg INTERFACE /bigobj)
    target_compile_definitions(frg INTERFACE _CRT_SECURE_NO_WARNINGS)
endif()

# Runtime GLSL compilation (Lesson 21) uses shaderc, which the Vulkan SDK ships. Prefer the SHARED
# library, as TestEngine does: the SDK's static "combined" one is built for Release and will not link
# into a Debug build.
# Without shaderc, everything else builds, and the one test that asks for the compiler says so.
# An app linked with the shared one needs shaderc_shared.dll to start: frg_add_app copies it beside the app.
find_path(SHADERC_INCLUDE shaderc/shaderc.hpp HINTS "$ENV{VULKAN_SDK}/include" "$ENV{VULKAN_SDK}/Include")
find_library(SHADERC_LIBRARY NAMES shaderc_shared shaderc HINTS "$ENV{VULKAN_SDK}/lib" "$ENV{VULKAN_SDK}/Lib")
find_file(FRG_SHADERC_DLL shaderc_shared.dll HINTS "$ENV{VULKAN_SDK}/Bin" "$ENV{VULKAN_SDK}/bin" NO_DEFAULT_PATH)
if(SHADERC_INCLUDE AND SHADERC_LIBRARY)
    target_include_directories(frg INTERFACE "${SHADERC_INCLUDE}")
    target_link_libraries(frg INTERFACE "${SHADERC_LIBRARY}")
    target_compile_definitions(frg INTERFACE FRG_HAS_SHADERC=1)
elseif(TARGET Vulkan::shaderc_combined)
    target_link_libraries(frg INTERFACE Vulkan::shaderc_combined)
    target_compile_definitions(frg INTERFACE FRG_HAS_SHADERC=1)
    unset(FRG_SHADERC_DLL CACHE)                          # linked statically: no DLL to ship
else()
    message(STATUS "shaderc not found: GLSL cannot be compiled at runtime; .spv files still load")
    unset(FRG_SHADERC_DLL CACHE)
endif()

# Window support: GLFW, built here from its source, so an app opens a window anywhere (FRG_HAS_GLFW).
set(FRG_EXPORTED frg)
if(FRG_WITH_GLFW)
    if(NOT FRG_GLFW_DIR)
        foreach(dir "${FRG_THIRD_PARTY}/glfw" "${CMAKE_CURRENT_SOURCE_DIR}/../shadertool/third_party/glfw")
            if(NOT FRG_GLFW_DIR AND EXISTS "${dir}/CMakeLists.txt")
                set(FRG_GLFW_DIR "${dir}")
            endif()
        endforeach()
    endif()
    if(NOT EXISTS "${FRG_GLFW_DIR}/CMakeLists.txt")
        message(FATAL_ERROR "FRG_WITH_GLFW is on, and GLFW's source is not found: set FRG_GLFW_DIR")
    endif()
    foreach(off GLFW_BUILD_EXAMPLES GLFW_BUILD_TESTS GLFW_BUILD_DOCS GLFW_INSTALL)
        set(${off} OFF CACHE BOOL "" FORCE)
    endforeach()
    add_subdirectory("${FRG_GLFW_DIR}" glfw)
    target_link_libraries(frg INTERFACE glfw)
    target_compile_definitions(frg INTERFACE FRG_HAS_GLFW=1)
    list(APPEND FRG_EXPORTED glfw)
endif()

# Your implementations. The scripts pick these up automatically; CMake needs to
# be told, so re-run cmake after adding a file here.
file(GLOB_RECURSE FRG_SOURCES CONFIGURE_DEPENDS src/*.cpp)   # src/<Module>/<Name>.cpp
if(FRG_SOURCES)
    add_library(frg_impl STATIC ${FRG_SOURCES})
    target_link_libraries(frg_impl PUBLIC frg)
    add_library(frg::frg_impl ALIAS frg_impl)
    list(APPEND FRG_EXPORTED frg_impl)
endif()
add_library(frg::frg ALIAS frg)

include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/FrgApp.cmake")

# install: lib/frg_impl.lib (and glfw3.lib), include/ (FRG's headers, glm, stb_image.h, GLFW's), lib/cmake/frg/ (the
# package find_package(frg) reads), bin/shaderc_shared.dll.
install(TARGETS ${FRG_EXPORTED} EXPORT frgTargets ARCHIVE DESTINATION lib LIBRARY DESTINATION lib RUNTIME DESTINATION bin)
install(DIRECTORY include/ DESTINATION include)
install(DIRECTORY "${FRG_THIRD_PARTY}/glm" DESTINATION include)
install(FILES "${FRG_THIRD_PARTY}/stb_image.h" DESTINATION include)
if(FRG_WITH_GLFW)
    install(DIRECTORY "${FRG_GLFW_DIR}/include/GLFW" DESTINATION include)
endif()
if(FRG_SHADERC_DLL)
    install(FILES "${FRG_SHADERC_DLL}" DESTINATION bin)
endif()
install(EXPORT frgTargets NAMESPACE frg:: DESTINATION lib/cmake/frg)
install(FILES cmake/frgConfig.cmake cmake/FrgApp.cmake DESTINATION lib/cmake/frg)

if(FRG_BUILD_TESTS AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests")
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
endif()
