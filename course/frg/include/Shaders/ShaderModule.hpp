/**
 * @file    ShaderModule.hpp
 * @brief   A compiled SPIR-V module.
 * @details Design discussion: lessons/21-pipeline-builder.html
 */
#pragma once

#include <Core/Log.hpp>
#include <Core/Result.hpp>
#include <Core/UniqueHandle.hpp>

#include <vulkan/vulkan.h>

#include <cstdint>
#include <filesystem>
#include <optional>
#include <span>
#include <string_view>
#include <string>
#include <vector>

namespace FRG::Devices
{
class Device;
} // namespace FRG::Devices

namespace FRG::Shaders
{


enum class ShaderStage
{
    Vertex, Fragment, Compute, Geometry, TessControl, TessEval,
    Task, Mesh,                                                           ///< Lesson 89
    RayGeneration, AnyHit, ClosestHit, Miss, Intersection, Callable,      ///< Lesson 119
};

/// @brief   The stage's Vulkan bit: VK_SHADER_STAGE_FRAGMENT_BIT for ShaderStage::Fragment, and so on for all fourteen.
[[nodiscard]] VkShaderStageFlagBits ToVulkan(ShaderStage stage) noexcept;

/// @brief   The stage's name as a person says it: "Vertex", "Tessellation control", "Ray generation".
[[nodiscard]] std::string_view NameOf(ShaderStage stage) noexcept;

/**
 * @brief   The stage a file's extension names — glslang's convention: .vert .frag .comp .geom .tesc
 *          .tese .task .mesh .rgen .rahit .rchit .rmiss .rint .rcall — looking past a final .spv, so
 *          "lit.frag.spv" is a fragment shader too. Nothing, if the extension names no stage.
 */
[[nodiscard]] std::optional<ShaderStage> StageFromExtension(const std::filesystem::path& path);

/// One shader's SPIR-V, and where it came from.
struct ShaderCode final
{
    std::vector<uint32_t>  spirv;
    ShaderStage            stage{ShaderStage::Vertex};
    std::filesystem::path  source;               ///< the full path; empty for code given in memory
    bool                   compiled{false};      ///< compiled from GLSL here, not loaded as SPIR-V
    double                 milliseconds{0.0};    ///< how long compiling (or loading) took
};

/// A preprocessor definition for GLSL: #define name value.
struct ShaderDefine final
{
    std::string name;
    std::string value;
};

/// @brief   Whether this build can compile GLSL at runtime: true when built with shaderc
///          (FRG_HAS_SHADERC). The Vulkan SDK ships it; TestEngine and CMake link it when found.
[[nodiscard]] bool ShaderCompilerAvailable() noexcept;

/**
 * @brief   Compiles GLSL @p source for @p stage with shaderc: Vulkan 1.3, with debug information so a
 *          frame debugger can show the source. @p name — normally the file's full path — is used in
 *          the compiler's messages, so an error reads "C:/dev/demo/shaders/lit.frag:23: error: ...",
 *          which the course interface turns into a link to that line. #include "x.glsl" is resolved
 *          relative to @p name's directory.
 * @return  The SPIR-V; or Error{ShaderCompileFailed} carrying the compiler's messages; or
 *          Error{NotSupported} if ShaderCompilerAvailable() is false.
 * @par What to log
 * Success, at Info: "Fragment shader compiled: C:/dev/demo/shaders/lit.frag (2,016 bytes of SPIR-V,
 * 3.9 ms)". Failure, at Error, once: "Fragment shader failed to compile: <name>" and the messages.
 */
[[nodiscard]] Core::Result<ShaderCode> CompileGlsl(std::string_view source, ShaderStage stage,
                                             const std::filesystem::path& name,
                                             std::span<const ShaderDefine> defines = {});

/**
 * @brief   Loads the shader in @p path: a .spv file is read and checked — its size a multiple of 4, its
 *          first word SPIR-V's magic number 0x07230203 — and anything else is compiled as GLSL. The path
 *          is made absolute, so every message names the file in full.
 * @return  The code; Error{FileNotFound} naming the full path; Error{InvalidSpirv}; or a compile error.
 * @par What to log
 * A .spv, at Info: "Fragment shader loaded: <full path> (2,016 bytes of SPIR-V)". A compile logs as
 * CompileGlsl says. Errors this function produces itself, once.
 */
[[nodiscard]] Core::Result<ShaderCode> LoadShaderCode(const std::filesystem::path& path, ShaderStage stage,
                                                std::span<const ShaderDefine> defines = {});

/// @brief   The same, with the stage taken from the extension: Error{InvalidArgument} if it names none.
[[nodiscard]] Core::Result<ShaderCode> LoadShaderCode(const std::filesystem::path& path,
                                                std::span<const ShaderDefine> defines = {});

class ShaderModule final
{
public:
    /// @brief Creates from SPIR-V words already in memory. Refuses words that are not SPIR-V - fewer than the five header
    ///        words, or a first word other than the magic number 0x07230203 - with Error{InvalidSpirv}, before the
    ///        driver sees them: a driver given garbage may crash rather than refuse.
    [[nodiscard]] static Core::Result<ShaderModule> Create(const Devices::Device& device,
                                                     std::span<const uint32_t> spirv,
                                                     ShaderStage stage);

    /// @brief A module from code LoadShaderCode or CompileGlsl produced.
    [[nodiscard]] static Core::Result<ShaderModule> Create(const Devices::Device& device, const ShaderCode& code);
    /// @brief LoadShaderCode, then Create: a .spv or a GLSL file, the stage given or from the extension.
    [[nodiscard]] static Core::Result<ShaderModule> FromFile(const Devices::Device& device,
                                                       const std::filesystem::path& path,
                                                       ShaderStage stage);
    [[nodiscard]] static Core::Result<ShaderModule> FromFile(const Devices::Device& device,
                                                       const std::filesystem::path& path);

    ~ShaderModule() = default;
    ShaderModule(const ShaderModule&)            = delete;
    ShaderModule& operator=(const ShaderModule&) = delete;
    ShaderModule(ShaderModule&&) noexcept        = default;
    ShaderModule& operator=(ShaderModule&&) noexcept = default;

    [[nodiscard]] VkShaderModule Handle() const noexcept;
    [[nodiscard]] ShaderStage    Stage() const noexcept;

    /// @brief The SPIR-V words, retained so reflection can run later.
    [[nodiscard]] std::span<const uint32_t> Spirv() const noexcept;

private:
    ShaderModule() = default;

    struct ModuleDeleter final
    {
        VkDevice owner{VK_NULL_HANDLE};
        void operator()(VkShaderModule handle) const noexcept;
    };

    Core::UniqueHandle<VkShaderModule, ModuleDeleter> module_;
    ShaderStage           stage_{ShaderStage::Vertex};
    std::vector<uint32_t> spirv_;
};

} // namespace FRG::Shaders