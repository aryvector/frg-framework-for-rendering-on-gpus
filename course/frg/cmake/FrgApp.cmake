# frg_add_app(<name> <folder>): an app laid out as the course's apps are, <folder>/Source/ with main.cpp, the app's
# .hpp/.cpp and its shaders. The .exe gets Source/ copied beside it, because an app built without FRG_APP_FOLDER finds its
# shaders in <the .exe's folder>/Source (Framework/Run.hpp), and shaderc_shared.dll when FRG was linked with it, because
# the .exe does not start without it on a PC that has no Vulkan SDK.
# Read by frg/CMakeLists.txt, and by frgConfig.cmake after find_package(frg).
function(frg_add_app name folder)
    file(GLOB sources CONFIGURE_DEPENDS "${folder}/Source/*.cpp")
    if(NOT sources)
        message(FATAL_ERROR "frg_add_app(${name}): ${folder}/Source has no .cpp file")
    endif()
    add_executable(${name} ${sources})
    target_link_libraries(${name} PRIVATE frg::frg_impl)
    add_custom_command(TARGET ${name} POST_BUILD
        COMMAND "${CMAKE_COMMAND}" -E copy_directory "${folder}/Source" "$<TARGET_FILE_DIR:${name}>/Source")
    if(FRG_SHADERC_DLL)
        add_custom_command(TARGET ${name} POST_BUILD
            COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${FRG_SHADERC_DLL}" "$<TARGET_FILE_DIR:${name}>")
    endif()
endfunction()
