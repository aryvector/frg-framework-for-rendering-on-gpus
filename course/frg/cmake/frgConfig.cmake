# find_package(frg): an installed FRG (cmake --install from frg/CMakeLists.txt). Gives frg::frg (the headers),
# frg::frg_impl (the library) and frg_add_app (FrgApp.cmake).
include(CMakeFindDependencyMacro)
find_dependency(Vulkan)
find_dependency(Threads)                                  # GLFW's, when it was built with window support
include("${CMAKE_CURRENT_LIST_DIR}/frgTargets.cmake")
get_filename_component(_frg_prefix "${CMAKE_CURRENT_LIST_DIR}/../../.." ABSOLUTE)
if(EXISTS "${_frg_prefix}/bin/shaderc_shared.dll")
    set(FRG_SHADERC_DLL "${_frg_prefix}/bin/shaderc_shared.dll")
endif()
unset(_frg_prefix)
include("${CMAKE_CURRENT_LIST_DIR}/FrgApp.cmake")
