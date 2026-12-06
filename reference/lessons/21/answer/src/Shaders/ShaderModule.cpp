#include "Pch.hpp"   // the standard library, for this module (frg/src/Shaders/Pch.hpp)
#include <Shaders/ShaderModule.hpp>

#include <Devices/Device.hpp>

#if defined(FRG_HAS_SHADERC) && FRG_HAS_SHADERC
#include <shaderc/shaderc.hpp>

using namespace FRG::Core;
using namespace FRG::Devices;
#endif

namespace FRG::Shaders
{
//@@ step 8
FRG_LOG_CATEGORY_FILE(Shader)

VkShaderStageFlagBits ToVulkan(ShaderStage stage) noexcept
{
    switch (stage)
    {
    case ShaderStage::Vertex:        return VK_SHADER_STAGE_VERTEX_BIT;
    case ShaderStage::Fragment:      return VK_SHADER_STAGE_FRAGMENT_BIT;
    case ShaderStage::Compute:       return VK_SHADER_STAGE_COMPUTE_BIT;
    case ShaderStage::Geometry:      return VK_SHADER_STAGE_GEOMETRY_BIT;
    case ShaderStage::TessControl:   return VK_SHADER_STAGE_TESSELLATION_CONTROL_BIT;
    case ShaderStage::TessEval:      return VK_SHADER_STAGE_TESSELLATION_EVALUATION_BIT;
    case ShaderStage::Task:          return VK_SHADER_STAGE_TASK_BIT_EXT;
    case ShaderStage::Mesh:          return VK_SHADER_STAGE_MESH_BIT_EXT;
    case ShaderStage::RayGeneration: return VK_SHADER_STAGE_RAYGEN_BIT_KHR;
    case ShaderStage::AnyHit:        return VK_SHADER_STAGE_ANY_HIT_BIT_KHR;
    case ShaderStage::ClosestHit:    return VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR;
    case ShaderStage::Miss:          return VK_SHADER_STAGE_MISS_BIT_KHR;
    case ShaderStage::Intersection:  return VK_SHADER_STAGE_INTERSECTION_BIT_KHR;
    case ShaderStage::Callable:      return VK_SHADER_STAGE_CALLABLE_BIT_KHR;
    }
    return VK_SHADER_STAGE_VERTEX_BIT;                          // not reached: every stage has its case
}

std::string_view NameOf(ShaderStage stage) noexcept
{
    switch (stage)
    {
    case ShaderStage::Vertex:        return "Vertex";
    case ShaderStage::Fragment:      return "Fragment";
    case ShaderStage::Compute:       return "Compute";
    case ShaderStage::Geometry:      return "Geometry";
    case ShaderStage::TessControl:   return "Tessellation control";
    case ShaderStage::TessEval:      return "Tessellation evaluation";
    case ShaderStage::Task:          return "Task";
    case ShaderStage::Mesh:          return "Mesh";
    case ShaderStage::RayGeneration: return "Ray generation";
    case ShaderStage::AnyHit:        return "Any-hit";
    case ShaderStage::ClosestHit:    return "Closest-hit";
    case ShaderStage::Miss:          return "Miss";
    case ShaderStage::Intersection:  return "Intersection";
    case ShaderStage::Callable:      return "Callable";
    }
    return "Unknown";
}

std::optional<ShaderStage> StageFromExtension(const std::filesystem::path& path)
{
    // "lit.frag.spv" is a fragment shader too: look past a final .spv.
    const std::filesystem::path named = path.extension() == ".spv" ? path.stem() : path;
    static const std::pair<const char*, ShaderStage> kExtensions[] = {
        {".vert", ShaderStage::Vertex},        {".frag", ShaderStage::Fragment},     {".comp", ShaderStage::Compute},
        {".geom", ShaderStage::Geometry},      {".tesc", ShaderStage::TessControl},  {".tese", ShaderStage::TessEval},
        {".task", ShaderStage::Task},          {".mesh", ShaderStage::Mesh},         {".rgen", ShaderStage::RayGeneration},
        {".rahit", ShaderStage::AnyHit},       {".rchit", ShaderStage::ClosestHit},  {".rmiss", ShaderStage::Miss},
        {".rint", ShaderStage::Intersection},  {".rcall", ShaderStage::Callable}};
    const std::string extension = named.extension().string();
    for (const auto& [text, stage] : kExtensions)
        if (extension == text)
            return stage;
    return std::nullopt;                                        // common.glsl, shader.spv: no stage named
}
//@@ end

//@@ step 9
bool ShaderCompilerAvailable() noexcept
{
#if defined(FRG_HAS_SHADERC) && FRG_HAS_SHADERC
    return true;
#else
    return false;
#endif
}

namespace
{
// "2,016": a byte count a person reads at a glance.
std::string Grouped(uint64_t n)
{
    const std::string digits = std::to_string(n);
    std::string out;
    for (size_t i = 0; i < digits.size(); ++i)
    {
        if (i != 0u && (digits.size() - i) % 3u == 0u)
            out += ',';
        out += digits[i];
    }
    return out;
}

double MillisecondsSince(std::chrono::steady_clock::time_point start)
{
    return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
}

// The path in full, without "..": every message names the file a person can open.
std::filesystem::path Absolute(const std::filesystem::path& path)
{
    std::error_code ec;
    const std::filesystem::path full = std::filesystem::absolute(path, ec);
    return (ec ? path : full).lexically_normal();
}

#if defined(FRG_HAS_SHADERC) && FRG_HAS_SHADERC
shaderc_shader_kind KindOf(ShaderStage stage)
{
    switch (stage)
    {
    case ShaderStage::Vertex:        return shaderc_vertex_shader;
    case ShaderStage::Fragment:      return shaderc_fragment_shader;
    case ShaderStage::Compute:       return shaderc_compute_shader;
    case ShaderStage::Geometry:      return shaderc_geometry_shader;
    case ShaderStage::TessControl:   return shaderc_tess_control_shader;
    case ShaderStage::TessEval:      return shaderc_tess_evaluation_shader;
    case ShaderStage::Task:          return shaderc_task_shader;
    case ShaderStage::Mesh:          return shaderc_mesh_shader;
    case ShaderStage::RayGeneration: return shaderc_raygen_shader;
    case ShaderStage::AnyHit:        return shaderc_anyhit_shader;
    case ShaderStage::ClosestHit:    return shaderc_closesthit_shader;
    case ShaderStage::Miss:          return shaderc_miss_shader;
    case ShaderStage::Intersection:  return shaderc_intersection_shader;
    case ShaderStage::Callable:      return shaderc_callable_shader;
    }
    return shaderc_vertex_shader;
}

// shaderc asks this for each #include, and keeps what it returns until it calls ReleaseInclude.
class FileIncluder final : public shaderc::CompileOptions::IncluderInterface
{
    struct Held
    {
        std::string name;
        std::string content;
        shaderc_include_result result{};
    };

public:
    shaderc_include_result* GetInclude(const char* requested, shaderc_include_type type, const char* requesting,
                                       size_t) override
    {
        auto held = std::make_unique<Held>();
        // #include "x.glsl" is beside the file that asks for it; #include <x.glsl> is taken as given.
        const std::filesystem::path wanted = type == shaderc_include_type_relative
            ? std::filesystem::path(requesting).parent_path() / requested
            : std::filesystem::path(requested);
        std::ifstream in(wanted, std::ios::binary);
        if (in)
        {
            held->name = Absolute(wanted).generic_string();
            held->content.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
        }
        else
        {
            held->content = "cannot open " + Absolute(wanted).generic_string();   // with an empty name: shaderc's sign of failure
        }
        held->result = {held->name.data(), held->name.size(), held->content.data(), held->content.size(), held.get()};
        return &held.release()->result;
    }

    void ReleaseInclude(shaderc_include_result* result) override
    {
        delete static_cast<Held*>(result->user_data);
    }
};
#endif
} // namespace

Result<ShaderCode> CompileGlsl(std::string_view source, ShaderStage stage, const std::filesystem::path& name,
                               std::span<const ShaderDefine> defines)
{
#if defined(FRG_HAS_SHADERC) && FRG_HAS_SHADERC
    const auto start = std::chrono::steady_clock::now();
    shaderc::Compiler compiler;
    shaderc::CompileOptions options;
    options.SetTargetEnvironment(shaderc_target_env_vulkan, shaderc_env_version_vulkan_1_3);
    options.SetGenerateDebugInfo();                             // a frame debugger can show the source
    for (const ShaderDefine& define : defines)
        options.AddMacroDefinition(define.name, define.value);
    options.SetIncluder(std::make_unique<FileIncluder>());

    const std::string label = name.generic_string();           // in every message: "C:/dev/demo/shaders/lit.frag:23: ..."
    const shaderc::SpvCompilationResult result =
        compiler.CompileGlslToSpv(source.data(), source.size(), KindOf(stage), label.c_str(), "main", options);
    if (result.GetCompilationStatus() != shaderc_compilation_status_success)
    {
        std::string messages = result.GetErrorMessage();
        while (!messages.empty() && messages.back() == '\n')
            messages.pop_back();
        LogError() << LogCategory() << NameOf(stage) << " shader failed to compile: " << label << "\n" << messages << End();
        return Error(ErrorCode::ShaderCompileFailed, messages);
    }

    ShaderCode code;
    code.spirv.assign(result.cbegin(), result.cend());
    code.stage = stage;
    code.source = name;
    code.compiled = true;
    code.milliseconds = MillisecondsSince(start);
    char took[32];
    std::snprintf(took, sizeof took, "%.1f", code.milliseconds);
    LogInfo() << LogCategory() << NameOf(stage) << " shader compiled: " << label << " ("
              << Grouped(code.spirv.size() * 4u) << " bytes of SPIR-V, " << took << " ms)" << End();
    return code;
#else
    (void)source; (void)stage; (void)defines;
    Error e(ErrorCode::NotSupported, "compiling " + name.generic_string() +
                                     " needs shaderc, which this build does not have: load a .spv instead");
    LogError() << LogCategory() << e << End();
    return e;
#endif
}
//@@ end

//@@ step 10
Result<ShaderCode> LoadShaderCode(const std::filesystem::path& path, ShaderStage stage,
                                  std::span<const ShaderDefine> defines)
{
    const auto start = std::chrono::steady_clock::now();
    const std::filesystem::path full = Absolute(path);          // first: every message names the whole path
    const auto fail = [](ErrorCode code, std::string why) -> Result<ShaderCode>
    {
        Error e(code, std::move(why));
        LogError() << LogCategory() << e << End();
        return e;
    };

    std::ifstream in(full, std::ios::binary);
    if (!in)
        return fail(ErrorCode::FileNotFound, full.generic_string() + " (no such file)");
    const std::string bytes((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());

    if (full.extension() != ".spv")                             // GLSL: compiled, and CompileGlsl logs it
        return CompileGlsl(bytes, stage, full, defines);

    if (bytes.empty() || bytes.size() % 4u != 0u)
        return fail(ErrorCode::InvalidSpirv,
                    full.generic_string() + ": " + Grouped(bytes.size()) + " bytes is not a whole number of 4-byte words");
    ShaderCode code;
    code.spirv.resize(bytes.size() / 4u);
    std::memcpy(code.spirv.data(), bytes.data(), bytes.size());
    if (code.spirv[0] != 0x07230203u)
    {
        char first[16];
        std::snprintf(first, sizeof first, "0x%08X", code.spirv[0]);
        return fail(ErrorCode::InvalidSpirv,
                    full.generic_string() + ": not SPIR-V (its first word is " + first + ", not 0x07230203)");
    }
    code.stage = stage;
    code.source = full;
    code.compiled = false;
    code.milliseconds = MillisecondsSince(start);
    LogInfo() << LogCategory() << NameOf(stage) << " shader loaded: " << full.generic_string() << " ("
              << Grouped(bytes.size()) << " bytes of SPIR-V)" << End();
    return code;
}

Result<ShaderCode> LoadShaderCode(const std::filesystem::path& path, std::span<const ShaderDefine> defines)
{
    const std::optional<ShaderStage> stage = StageFromExtension(path);
    if (!stage)
    {
        Error e(ErrorCode::InvalidArgument, Absolute(path).generic_string() +
                ": the extension names no shader stage (.vert, .frag, .comp, ...): give the stage");
        LogError() << LogCategory() << e << End();
        return e;
    }
    return LoadShaderCode(path, *stage, defines);
}
//@@ end

//@@ step 11
void ShaderModule::ModuleDeleter::operator()(VkShaderModule handle) const noexcept
{
    if (handle != VK_NULL_HANDLE && owner != VK_NULL_HANDLE)
        vkDestroyShaderModule(owner, handle, nullptr);
}

Result<ShaderModule> ShaderModule::Create(const Device& device, std::span<const uint32_t> spirv, ShaderStage stage)
{
    // Refused here, before the driver sees it: a driver given words that are not SPIR-V may crash rather than refuse.
    if (spirv.size() < 5u || spirv[0] != 0x07230203u)
    {
        std::string why;
        if (spirv.size() < 5u)
        {
            why = std::to_string(spirv.size()) + " words: fewer than SPIR-V's 5-word header";
        }
        else
        {
            char first[16];
            std::snprintf(first, sizeof first, "0x%08X", spirv[0]);
            why = std::string("the first word is ") + first + ", not the magic number 0x07230203";
        }
        Error e(ErrorCode::InvalidSpirv, "these words are not SPIR-V: " + why);
        LogError() << LogCategory() << e << End();
        return e;
    }
    VkShaderModuleCreateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
    info.codeSize = spirv.size() * 4u;                          // in bytes, not words
    info.pCode = spirv.data();
    VkShaderModule handle = VK_NULL_HANDLE;
    if (const VkResult r = vkCreateShaderModule(device.Handle(), &info, nullptr, &handle); r < 0)
    {
        Error e(ErrorCode::VulkanCallFailed, "vkCreateShaderModule", r);
        LogError() << LogCategory() << e << End();
        return e;
    }
    ShaderModule module;
    module.module_ = UniqueHandle<VkShaderModule, ModuleDeleter>(handle, ModuleDeleter{device.Handle()});
    module.stage_ = stage;
    module.spirv_.assign(spirv.begin(), spirv.end());           // kept, for reflection later
    return module;
}

Result<ShaderModule> ShaderModule::Create(const Device& device, const ShaderCode& code)
{
    return Create(device, code.spirv, code.stage);
}

Result<ShaderModule> ShaderModule::FromFile(const Device& device, const std::filesystem::path& path, ShaderStage stage)
{
    Result<ShaderCode> code = LoadShaderCode(path, stage);
    if (!code)
        return code.GetError();
    return Create(device, *code);
}

Result<ShaderModule> ShaderModule::FromFile(const Device& device, const std::filesystem::path& path)
{
    Result<ShaderCode> code = LoadShaderCode(path);
    if (!code)
        return code.GetError();
    return Create(device, *code);
}

VkShaderModule ShaderModule::Handle() const noexcept
{
    return module_.Get();
}

ShaderStage ShaderModule::Stage() const noexcept
{
    return stage_;
}

std::span<const uint32_t> ShaderModule::Spirv() const noexcept
{
    return spirv_;
}
//@@ end
} // namespace FRG::Shaders
