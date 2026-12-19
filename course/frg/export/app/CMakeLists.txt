cmake_minimum_required(VERSION 3.20)
# One app: its name is its folder's name. Built with the export (its CMakeLists.txt adds every apps/<name>), or on its
# own against an installed FRG:
#     cmake -S . -B build -DCMAKE_PREFIX_PATH=<the export folder>/install
#     cmake --build build --config Release
get_filename_component(FRG_APP "${CMAKE_CURRENT_SOURCE_DIR}" NAME)
string(REGEX REPLACE "[^A-Za-z0-9_-]" "_" FRG_APP "${FRG_APP}")   # a target's name: "my app (2)" gives my_app__2_
project(${FRG_APP} CXX)

if(NOT COMMAND frg_add_app)
    set(CMAKE_CXX_STANDARD 20)
    set(CMAKE_CXX_STANDARD_REQUIRED ON)
    find_package(frg CONFIG REQUIRED)
endif()
frg_add_app(${FRG_APP} "${CMAKE_CURRENT_SOURCE_DIR}")
