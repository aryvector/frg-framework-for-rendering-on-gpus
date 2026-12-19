// Lesson 153, Step 3: which SPIR-V version the framework's compiler setting gives. The framework compiles GLSL with
// shaderc, target Vulkan 1.3 (Lesson 21, Step 9); this asks shaderc the same way and prints the version word of the
// SPIR-V it returns. In a shell where cl runs (a VS Developer prompt), with the Vulkan SDK 1.4.357 installed:
//   cl /nologo /std:c++20 /EHsc /I "%VULKAN_SDK%\Include" spirv16.cpp /link /LIBPATH:"%VULKAN_SDK%\Lib" shaderc_shared.lib
//   spirv16.exe > spirv16.out
#include <shaderc/shaderc.hpp>

#include <cstdio>

int main()
{
    shaderc::Compiler       compiler;
    shaderc::CompileOptions options;
    options.SetTargetEnvironment(shaderc_target_env_vulkan, shaderc_env_version_vulkan_1_3);
    options.SetGenerateDebugInfo();
    const auto result = compiler.CompileGlslToSpv("#version 460\nlayout(local_size_x = 64) in;\nvoid main() {}\n",
                                                  shaderc_compute_shader, "empty.comp", options);
    if (result.GetCompilationStatus() != shaderc_compilation_status_success)
    {
        std::puts(result.GetErrorMessage().c_str());
        return 1;
    }
    const unsigned version = result.cbegin()[1];   // word 1 of a SPIR-V module: 0, major, minor, 0
    std::printf("shaderc, target Vulkan 1.3: SPIR-V %u.%u\n", (version >> 16) & 255u, (version >> 8) & 255u);
    return 0;
}
