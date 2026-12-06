// Lesson 21's traces, each with a check for every state its comments claim (frgtools/traces.py 21 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. Wrong versions: renders/variants.py.
// They run against the lesson's own answer (answer/src: ShaderModule.cpp, PipelineVariants.cpp,
// GraphicsPipelineBuilder.cpp, Pipeline.cpp, Buffer.cpp, linked before the reference engine, which supplies the earlier
// lessons). The GPU traces run on this machine's lavapipe with validation layer 1.4.357, through the engine's own
// Instance and Device, so only FRG's messenger hears the layer (VK_FALSE: it reports, and the call goes on).
// GLSL is compiled with shaderc (the system's libshaderc, linked as the SDK's would be).
#include <Commands/Command.hpp>
#include <Core/Log.hpp>
#include <Core/Result.hpp>
#include <Devices/Device.hpp>
#include <Devices/Instance.hpp>
#include <GpuMemory/MemoryAllocator.hpp>
#include <Pipelines/GraphicsPipelineBuilder.hpp>
#include <Pipelines/Pipeline.hpp>
#include <Resources/Buffer.hpp>
#include <Shaders/PipelineVariants.hpp>
#include <Shaders/ShaderModule.hpp>
#include <Shaders/SpirvReflection.hpp>
#include <vulkan/vulkan.h>
#include "/home/you/gpud-course/frg/tests/Test21Spirv.hpp"
#include "trace_support.hpp"

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <memory>
#include <span>
#include <string>
#include <vector>

using namespace FRG::Core;
using namespace FRG::Devices;
using namespace FRG::Commands;
using namespace FRG::GpuMemory;
using namespace FRG::Resources;
using namespace FRG::Shaders;
using namespace FRG::Pipelines;

// ---- what the code asks of Vulkan, seen from outside. These definitions take the place of the loader's for the calls
// the answer makes; each forwards to the real function through vkGetDeviceProcAddr (the layer's, then the driver's).
static VkDevice g_device = VK_NULL_HANDLE;
static int g_modulesCreated = 0, g_modulesDestroyed = 0, g_vertexBinds = 0, g_indexBinds = 0;
static uint32_t g_lastFirstBinding = ~0u;
static VkDeviceSize g_lastVertexOffset = ~VkDeviceSize{0};
extern "C" VKAPI_ATTR VkResult VKAPI_CALL vkCreateShaderModule(VkDevice device, const VkShaderModuleCreateInfo* info,
                                                               const VkAllocationCallbacks* callbacks, VkShaderModule* module)
{
    ++g_modulesCreated;
    const auto real = reinterpret_cast<PFN_vkCreateShaderModule>(vkGetDeviceProcAddr(device, "vkCreateShaderModule"));
    return real(device, info, callbacks, module);
}
extern "C" VKAPI_ATTR void VKAPI_CALL vkDestroyShaderModule(VkDevice device, VkShaderModule module, const VkAllocationCallbacks* callbacks)
{
    ++g_modulesDestroyed;
    const auto real = reinterpret_cast<PFN_vkDestroyShaderModule>(vkGetDeviceProcAddr(device, "vkDestroyShaderModule"));
    real(device, module, callbacks);
}
extern "C" VKAPI_ATTR void VKAPI_CALL vkCmdBindVertexBuffers(VkCommandBuffer cb, uint32_t first, uint32_t count,
                                                             const VkBuffer* buffers, const VkDeviceSize* offsets)
{
    ++g_vertexBinds;
    g_lastFirstBinding = first;
    g_lastVertexOffset = count > 0 ? offsets[0] : ~VkDeviceSize{0};
    const auto real = reinterpret_cast<PFN_vkCmdBindVertexBuffers>(vkGetDeviceProcAddr(g_device, "vkCmdBindVertexBuffers"));
    real(cb, first, count, buffers, offsets);
}
extern "C" VKAPI_ATTR void VKAPI_CALL vkCmdBindIndexBuffer(VkCommandBuffer cb, VkBuffer buffer, VkDeviceSize offset, VkIndexType type)
{
    ++g_indexBinds;
    const auto real = reinterpret_cast<PFN_vkCmdBindIndexBuffer>(vkGetDeviceProcAddr(g_device, "vkCmdBindIndexBuffer"));
    real(cb, buffer, offset, type);
}

// ---- a device as Lesson 10 makes one, with the validation layer on
struct Gpu
{
    Instance instance;   // first: destroyed last
    Device   device;
};
static std::unique_ptr<Gpu> MakeGpu()
{
    auto instance = InstanceBuilder().SetApplicationName("lesson 21 traces").SetValidation(true).Build();
    if (!instance) { std::printf("no instance: %s\n", instance.GetError().Detail().c_str()); std::exit(2); }
    DeviceBuilder builder;
    builder.SetPresentRequired(false);
    auto device = builder.Build(*instance);
    if (!device) { std::printf("no device: %s\n", device.GetError().Detail().c_str()); std::exit(2); }
    auto gpu = std::unique_ptr<Gpu>(new Gpu{std::move(instance).Value(), std::move(device).Value()});
    g_device = gpu->device.Handle();
    return gpu;
}

// ---- the log, kept in memory for the records a trace claims
struct Captured
{
    std::shared_ptr<MemorySink> sink = std::make_shared<MemorySink>();
    Captured() { Log::Reset(); Log::AddSink(sink); }
    ~Captured() { Log::Reset(); }
    size_t Count(LogLevel level) const
    {
        size_t n = 0;
        for (const LogRecord& r : sink->Records()) n += r.level == level;
        return n;
    }
    bool Starts(LogLevel level, const std::string& text) const
    {
        for (const LogRecord& r : sink->Records())
            if (r.level == level && r.message.rfind(text, 0) == 0) return true;
        return false;
    }
    bool Has(const std::string& text) const
    {
        for (const LogRecord& r : sink->Records())
            if (r.message.find(text) != std::string::npos) return true;
        return false;
    }
};

// ---- files the traces read
static const char* kDir = "C:/frg-lesson21";   // ok.frag's full name (23 characters) is 6 words of debug information: 183 words in all
static void WriteText(const std::string& name, const std::string& text)
{
    std::filesystem::create_directories(kDir);
    std::ofstream(std::filesystem::path(kDir) / name, std::ios::binary) << text;
}
static void WriteWords(const std::string& name, const std::vector<uint32_t>& words)
{
    std::filesystem::create_directories(kDir);
    std::ofstream(std::filesystem::path(kDir) / name, std::ios::binary)
        .write(reinterpret_cast<const char*>(words.data()), std::streamsize(words.size() * 4u));
}
static const std::string kOkFrag = "#version 460\n"
                                   "layout(location = 0) out vec4 colour;\n"
                                   "void main() { colour = vec4(1.0, 0.5, 0.25, 1.0); }\n";
static const std::string kBrokenFrag = "#version 460\nlayout(location = 0) out vec4 colour;\nvoid main() {\n"
                                       "    colour = normalise(vec4(1.0));\n}\n";
static const std::string kTintFrag = "#version 460\n#ifndef TINT\n#error TINT must be defined\n#endif\n"
                                     "layout(location = 0) out vec4 colour;\nvoid main() { colour = vec4(TINT); }\n";
static const std::string kUsesFrag = "#version 460\n#extension GL_GOOGLE_include_directive : require\n#include \"colour.glsl\"\n"
                                     "layout(location = 0) out vec4 colour;\nvoid main() { colour = Tint(); }\n";
static const std::string kColourGlsl = "vec4 Tint() { return vec4(0.2, 0.4, 0.6, 1.0); }\n";

// ---- made-up handles: numbers no Vulkan call is given
static VkShaderModule FakeModule(uintptr_t n) { return reinterpret_cast<VkShaderModule>(n); }
static VkPipelineLayout FakeLayout(uintptr_t n) { return reinterpret_cast<VkPipelineLayout>(n); }

static const std::string kWords183Bytes = "732 bytes of SPIR-V";

// =====================================================================================================================
// Step 2: a pointer into a vector that grows
TRACE(step2_vector)
{
    std::vector<VkFormat> formats;
    formats.reserve(1);                             // room for one
    formats.push_back(VK_FORMAT_R8G8B8A8_UNORM);    // formats: R8G8B8A8_UNORM, in block A
    const VkFormat* first = formats.data();         // first points into block A
    const uintptr_t blockA = reinterpret_cast<uintptr_t>(first);   //~
    CHECK(formats.capacity() == 1 && formats.size() == 1);
    formats.push_back(VK_FORMAT_D32_SFLOAT);        // no room: both moved to a bigger block B, block A freed
                                                    // first still points into block A
    CHECK(formats.size() == 2 && reinterpret_cast<uintptr_t>(formats.data()) != blockA);
    CHECK(reinterpret_cast<uintptr_t>(first) == blockA);
}

// =====================================================================================================================
// Step 8: stages and their names
TRACE(step8_stages)
{
    VkShaderStageFlagBits bit = ToVulkan(ShaderStage::TessControl);   // VK_SHADER_STAGE_TESSELLATION_CONTROL_BIT
    CHECK(bit == VK_SHADER_STAGE_TESSELLATION_CONTROL_BIT);
    std::string_view name = NameOf(ShaderStage::TessControl);         // "Tessellation control"
    CHECK(name == "Tessellation control");
    auto a = StageFromExtension("shaders/lit.frag");    // Fragment
    CHECK(a == ShaderStage::Fragment);
    auto b = StageFromExtension("lit.frag.spv");        // Fragment: the final .spv is looked past
    CHECK(b == ShaderStage::Fragment);
    WRONG("no_spv_lookpast", !b.has_value());
    auto c = StageFromExtension("common.glsl");         // empty: .glsl names no stage
    CHECK(!c.has_value());
    auto d = StageFromExtension("shader.spv");          // empty: past the .spv, "shader" has no extension
    CHECK(!d.has_value());
}

// Step 8: the table, every row; By hand 1
TRACE(byhand_step8_table)
{
    struct Row { ShaderStage stage; VkShaderStageFlagBits bit; const char* name; const char* extension; };
    const Row rows[] = {
        {ShaderStage::Vertex, VK_SHADER_STAGE_VERTEX_BIT, "Vertex", ".vert"},
        {ShaderStage::Fragment, VK_SHADER_STAGE_FRAGMENT_BIT, "Fragment", ".frag"},
        {ShaderStage::Compute, VK_SHADER_STAGE_COMPUTE_BIT, "Compute", ".comp"},
        {ShaderStage::Geometry, VK_SHADER_STAGE_GEOMETRY_BIT, "Geometry", ".geom"},
        {ShaderStage::TessControl, VK_SHADER_STAGE_TESSELLATION_CONTROL_BIT, "Tessellation control", ".tesc"},
        {ShaderStage::TessEval, VK_SHADER_STAGE_TESSELLATION_EVALUATION_BIT, "Tessellation evaluation", ".tese"},
        {ShaderStage::Task, VK_SHADER_STAGE_TASK_BIT_EXT, "Task", ".task"},
        {ShaderStage::Mesh, VK_SHADER_STAGE_MESH_BIT_EXT, "Mesh", ".mesh"},
        {ShaderStage::RayGeneration, VK_SHADER_STAGE_RAYGEN_BIT_KHR, "Ray generation", ".rgen"},
        {ShaderStage::AnyHit, VK_SHADER_STAGE_ANY_HIT_BIT_KHR, "Any-hit", ".rahit"},
        {ShaderStage::ClosestHit, VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR, "Closest-hit", ".rchit"},
        {ShaderStage::Miss, VK_SHADER_STAGE_MISS_BIT_KHR, "Miss", ".rmiss"},
        {ShaderStage::Intersection, VK_SHADER_STAGE_INTERSECTION_BIT_KHR, "Intersection", ".rint"},
        {ShaderStage::Callable, VK_SHADER_STAGE_CALLABLE_BIT_KHR, "Callable", ".rcall"},
    };
    for (const Row& r : rows)
    {
        CHECK(ToVulkan(r.stage) == r.bit);
        CHECK(NameOf(r.stage) == r.name);
        CHECK(StageFromExtension(std::string("x") + r.extension) == r.stage);
        CHECK(StageFromExtension(std::string("x") + r.extension + ".spv") == r.stage);
    }
    CHECK(!StageFromExtension("notes.frag.txt").has_value());
}

// =====================================================================================================================
// Step 9: compiling GLSL
TRACE(step9_compile)
{
    Captured log;                                                                 //~
    std::string source = "#version 460\n"
                         "layout(location = 0) out vec4 colour;\n"
                         "void main() { colour = vec4(1.0, 0.5, 0.25, 1.0); }\n";
    CHECK(source == kOkFrag);
    Result<ShaderCode> code = CompileGlsl(source, ShaderStage::Fragment, "C:/frg-lesson21/ok.frag");
        // code: 183 words, the first 0x07230203; stage Fragment; compiled true;
        //       source "C:/frg-lesson21/ok.frag"; milliseconds, how long it took
        // the log: one record, Info, category Shader,
        //   "Fragment shader compiled: C:/frg-lesson21/ok.frag (732 bytes of SPIR-V, " then the time and " ms)"
    CHECK(code.HasValue() && code->spirv.size() == 183 && code->spirv[0] == 0x07230203u);
    CHECK(code->stage == ShaderStage::Fragment && code->compiled && code->source == "C:/frg-lesson21/ok.frag" && code->milliseconds > 0.0);
    CHECK(log.sink->Records().size() == 1 && log.sink->Records()[0].level == LogLevel::Info && log.sink->Records()[0].category == "Shader");
    CHECK(log.Starts(LogLevel::Info, "Fragment shader compiled: C:/frg-lesson21/ok.frag (732 bytes of SPIR-V, "));
    CHECK(log.sink->Records()[0].message.size() > 4 && log.sink->Records()[0].message.substr(log.sink->Records()[0].message.size() - 4) == " ms)");
    CHECK(ShaderCompilerAvailable());
}

// Step 9: the table's rows and the By-hand answers
TRACE(byhand_step9)
{
    Captured log;
    // the broken shader: line 4
    auto broken = CompileGlsl(kBrokenFrag, ShaderStage::Fragment, "C:/frg-lesson21/broken.frag");
    CHECK(!broken && broken.GetError().Code() == ErrorCode::ShaderCompileFailed);
    CHECK(broken.GetError().Detail().rfind("C:/frg-lesson21/broken.frag:4: error: 'normalise' : no matching overloaded function found", 0) == 0);
    CHECK(broken.GetError().Detail().back() != '\n');
    CHECK(log.Count(LogLevel::Error) == 1 && log.sink->Records().size() == 1);
    CHECK(log.Starts(LogLevel::Error, "Fragment shader failed to compile: C:/frg-lesson21/broken.frag\nC:/frg-lesson21/broken.frag:4: error:"));
    // the define
    auto noDefine = CompileGlsl(kTintFrag, ShaderStage::Fragment, "C:/frg-lesson21/tint.frag");
    CHECK(!noDefine && noDefine.GetError().Code() == ErrorCode::ShaderCompileFailed);
    CHECK(noDefine.GetError().Detail().rfind("C:/frg-lesson21/tint.frag:3: error: '#error' : TINT must be defined", 0) == 0);
    const ShaderDefine tint[] = {{"TINT", "0.5"}};
    auto withDefine = CompileGlsl(kTintFrag, ShaderStage::Fragment, "C:/frg-lesson21/tint.frag", tint);
    CHECK(withDefine.HasValue() && withDefine->spirv[0] == 0x07230203u);
    WRONG("defines_ignored", !withDefine.HasValue());
    // the include, beside the file, while the program runs in another folder
    WriteText("colour.glsl", kColourGlsl);
    CHECK(std::filesystem::current_path() != std::filesystem::path(kDir));
    auto uses = CompileGlsl(kUsesFrag, ShaderStage::Fragment, "C:/frg-lesson21/uses.frag");
    CHECK(uses.HasValue());
    WRONG("include_from_cwd", !uses.HasValue());
    // the Deeper box: a message about an included file names its full path
    WriteText("bad.glsl", "vec4 Tint() { return nothing; }\n");
    const std::string usesBad = "#version 460\n#extension GL_GOOGLE_include_directive : require\n#include \"bad.glsl\"\n"
                                "layout(location = 0) out vec4 colour;\nvoid main() { colour = Tint(); }\n";
    auto bad = CompileGlsl(usesBad, ShaderStage::Fragment, "C:/frg-lesson21/usesbad.frag");
    CHECK(!bad && bad.GetError().Detail().find("C:/frg-lesson21/bad.glsl:1: error:") != std::string::npos);
    std::filesystem::remove_all(kDir);
}

// =====================================================================================================================
// Step 10: loading a shader's code
TRACE(step10_load)
{
    Captured log;                                                                 //~
    WriteText("ok.frag", kOkFrag);                                                //~
    WriteWords("ok.frag.spv", CompileGlsl(kOkFrag, ShaderStage::Fragment, "C:/frg-lesson21/ok.frag").Value().spirv);   //~
    log.sink->Clear();                                                            //~
    Result<ShaderCode> code = LoadShaderCode("C:/frg-lesson21/ok.frag");
        // compiled by CompileGlsl: 183 words, stage Fragment, from the name; compiled true
    CHECK(code.HasValue() && code->spirv.size() == 183 && code->stage == ShaderStage::Fragment && code->compiled);
    CHECK(log.sink->Records().size() == 1 && log.Starts(LogLevel::Info, "Fragment shader compiled: C:/frg-lesson21/ok.frag (732 bytes"));
    log.sink->Clear();                                                            //~
    Result<ShaderCode> spv = LoadShaderCode("C:/frg-lesson21/ok.frag.spv");
        // the same 183 words; stage Fragment; compiled false
        // the log, at Info: "Fragment shader loaded: C:/frg-lesson21/ok.frag.spv (732 bytes of SPIR-V)"
    CHECK(spv.HasValue() && spv->spirv == code->spirv && spv->stage == ShaderStage::Fragment && !spv->compiled);
    CHECK(spv->source == "C:/frg-lesson21/ok.frag.spv");
    CHECK(log.sink->Records().size() == 1 && log.sink->Records()[0].level == LogLevel::Info &&
          log.sink->Records()[0].message == "Fragment shader loaded: C:/frg-lesson21/ok.frag.spv (732 bytes of SPIR-V)");
    log.sink->Clear();                                                            //~
    Result<ShaderCode> gone = LoadShaderCode("C:/frg-lesson21/sub/../gone.frag");
        // FileNotFound: "C:/frg-lesson21/gone.frag (no such file)", logged once, at Error
    CHECK(!gone && gone.GetError().Code() == ErrorCode::FileNotFound && gone.GetError().Detail() == "C:/frg-lesson21/gone.frag (no such file)");
    CHECK(log.sink->Records().size() == 1 && log.Count(LogLevel::Error) == 1);
    std::filesystem::remove_all(kDir);                                            //~
}

// Step 10: the table's rows, the log line of the page, the By-hand answers
TRACE(byhand_step10)
{
    Captured log;
    WriteText("odd.spv", std::string("\x03\x02\x23\x07\x00", 5));
    WriteText("text.spv", "void main() {}\n\n");
    WriteText("common.glsl", "void Helper() {}\n");
    WriteText("broken.frag", kBrokenFrag);
    WriteText("empty.spv", "");
    auto odd = LoadShaderCode("C:/frg-lesson21/odd.spv", ShaderStage::Vertex);
    CHECK(!odd && odd.GetError().Code() == ErrorCode::InvalidSpirv &&
          odd.GetError().Detail() == "C:/frg-lesson21/odd.spv: 5 bytes is not a whole number of 4-byte words");
    CHECK(std::filesystem::file_size("C:/frg-lesson21/text.spv") == 16);
    auto text = LoadShaderCode("C:/frg-lesson21/text.spv", ShaderStage::Vertex);
    CHECK(!text && text.GetError().Code() == ErrorCode::InvalidSpirv &&
          text.GetError().Detail() == "C:/frg-lesson21/text.spv: not SPIR-V (its first word is 0x64696F76, not 0x07230203)");
    uint32_t firstWord = 0;
    std::memcpy(&firstWord, "void", 4);
    CHECK(firstWord == 0x64696F76u);
    auto common = LoadShaderCode("C:/frg-lesson21/common.glsl");
    CHECK(!common && common.GetError().Code() == ErrorCode::InvalidArgument &&
          common.GetError().Detail() == "C:/frg-lesson21/common.glsl: the extension names no shader stage (.vert, .frag, .comp, ...): give the stage");
    auto empty = LoadShaderCode("C:/frg-lesson21/empty.spv", ShaderStage::Vertex);
    CHECK(!empty && empty.GetError().Code() == ErrorCode::InvalidSpirv &&
          empty.GetError().Detail() == "C:/frg-lesson21/empty.spv: 0 bytes is not a whole number of 4-byte words");
    auto relative = LoadShaderCode("shaders/gone.frag");
    CHECK(!relative && relative.GetError().Code() == ErrorCode::FileNotFound &&
          relative.GetError().Detail() == (std::filesystem::current_path() / "shaders/gone.frag").generic_string() + " (no such file)");
    CHECK(log.Count(LogLevel::Error) == 5 && log.sink->Records().size() == 5);
    log.sink->Clear();
    auto broken = LoadShaderCode("C:/frg-lesson21/broken.frag");
    CHECK(!broken && broken.GetError().Code() == ErrorCode::ShaderCompileFailed);
    CHECK(log.Count(LogLevel::Error) == 1);
    WRONG("glsl_logged_twice", log.Count(LogLevel::Error) == 2);
    // the page's log line, the size grouped: 504 bytes
    log.sink->Clear();
    WriteWords("p.frag.spv", std::vector<uint32_t>(std::begin(test21::k_push_frag), std::end(test21::k_push_frag)));
    auto push = LoadShaderCode("C:/frg-lesson21/p.frag.spv");
    CHECK(push.HasValue() && log.sink->Records().size() == 1 && log.sink->Records()[0].message == "Fragment shader loaded: C:/frg-lesson21/p.frag.spv (504 bytes of SPIR-V)");
    std::filesystem::remove_all(kDir);
}

// =====================================================================================================================
// Step 11: the shader module
TRACE(step11_module)
{
    auto gpu = MakeGpu(); const Device& device = gpu->device;                    //~
    Captured log;                                                                 //~
    WriteText("ok.frag", kOkFrag);                                                //~
    Result<ShaderCode> code = LoadShaderCode("C:/frg-lesson21/ok.frag");             //~
    log.sink->Clear();                                                            //~
    const int created = g_modulesCreated;                                         //~
    Result<ShaderModule> module = ShaderModule::Create(device, *code);
        // module->Handle(): a VkShaderModule, not VK_NULL_HANDLE; Stage() Fragment; Spirv() 183 words
    CHECK(module.HasValue() && module->Handle() != VK_NULL_HANDLE && module->Stage() == ShaderStage::Fragment);
    CHECK(module->Spirv().size() == 183 && module->Spirv()[0] == 0x07230203u && g_modulesCreated == created + 1);
    const uint32_t cut[] = {0x07230203u, 0x00010600u, 0u};
    Result<ShaderModule> tooShort = ShaderModule::Create(device, cut, ShaderStage::Vertex);
        // InvalidSpirv: "these words are not SPIR-V: 3 words: fewer than SPIR-V's 5-word header"
        // logged at Error; vkCreateShaderModule never called
    CHECK(!tooShort && tooShort.GetError().Code() == ErrorCode::InvalidSpirv &&
          tooShort.GetError().Detail() == "these words are not SPIR-V: 3 words: fewer than SPIR-V's 5-word header");
    CHECK(log.Count(LogLevel::Error) == 1 && g_modulesCreated == created + 1);
    std::filesystem::remove_all(kDir);                                            //~
}

TRACE(byhand_step11)
{
    auto gpu = MakeGpu(); const Device& device = gpu->device;
    Captured log;
    const uint32_t garbage[] = {0xDEADBEEFu, 0u, 0u, 0u, 0u, 0u};
    auto g = ShaderModule::Create(device, garbage, ShaderStage::Vertex);
    CHECK(!g && g.GetError().Code() == ErrorCode::InvalidSpirv &&
          g.GetError().Detail() == "these words are not SPIR-V: the first word is 0xDEADBEEF, not the magic number 0x07230203");
    WriteWords("ok.frag.spv", CompileGlsl(kOkFrag, ShaderStage::Fragment, "C:/frg-lesson21/ok.frag").Value().spirv);
    auto fromFile = ShaderModule::FromFile(device, "C:/frg-lesson21/ok.frag.spv");
    CHECK(fromFile.HasValue() && fromFile->Stage() == ShaderStage::Fragment && fromFile->Spirv().size() == 183);
    log.sink->Clear();
    auto gone = ShaderModule::FromFile(device, "C:/frg-lesson21/gone.frag");
    CHECK(!gone && gone.GetError().Code() == ErrorCode::FileNotFound && log.sink->Records().size() == 1);
    std::filesystem::remove_all(kDir);
}

// =====================================================================================================================
// Step 12: the description
TRACE(step12_info)
{
    Specialization spec;
    spec.entries = {{0u, 0u, 4u}};          // constant 0: its value at byte 0, 4 bytes long
    spec.data = {200u};                     // that value: 200
    VkSpecializationInfo info = spec.Info();
        // mapEntryCount 1, pMapEntries spec.entries.data()
        // dataSize 4: in bytes, not values; pData spec.data.data()
    CHECK(info.mapEntryCount == 1 && info.pMapEntries == spec.entries.data());
    CHECK(info.dataSize == 4 && info.pData == spec.data.data());
    WRONG("datasize_values", info.dataSize == 1);
}

TRACE(step12_defaults)
{
    GraphicsPipelineDesc desc;
        // rasterization: its sType; polygonMode FILL, cullMode BACK_BIT, frontFace COUNTER_CLOCKWISE, lineWidth 1
        // multisample:   its sType; rasterizationSamples 1
        // depthStencil:  its sType; depthTestEnable off, depthWriteEnable on, depthCompareOp LESS
    const auto& r = desc.rasterization;                                           //~
    CHECK(r.sType == VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO && r.polygonMode == VK_POLYGON_MODE_FILL);
    CHECK(r.cullMode == VK_CULL_MODE_BACK_BIT && r.frontFace == VK_FRONT_FACE_COUNTER_CLOCKWISE && r.lineWidth == 1.0f);
    CHECK(desc.multisample.sType == VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO && desc.multisample.rasterizationSamples == VK_SAMPLE_COUNT_1_BIT);
    const auto& z = desc.depthStencil;                                            //~
    CHECK(z.sType == VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO && z.depthTestEnable == VK_FALSE);
    CHECK(z.depthWriteEnable == VK_TRUE && z.depthCompareOp == VK_COMPARE_OP_LESS);
    GraphicsPipelineBuilder b;
    b.SetCullMode(CullMode::None).AddColorAttachment(VK_FORMAT_R8_UNORM);   // cullMode NONE, 1 attachment
    CHECK(b.Desc().rasterization.cullMode == VK_CULL_MODE_NONE && b.Desc().colorAttachments.size() == 1);
    b.Reset();                                                              // cullMode BACK_BIT again, no attachments
    CHECK(b.Desc().rasterization.cullMode == VK_CULL_MODE_BACK_BIT && b.Desc().colorAttachments.empty());
    WRONG("reset_by_hand", b.Desc().rasterization.cullMode == VK_CULL_MODE_NONE && b.Desc().colorAttachments.empty());
}

// Step 12: the rest of the defaults ("Every other field is zero"), the blend table, the page's 0x80
TRACE(byhand_step12)
{
    GraphicsPipelineDesc d;
    VkPipelineRasterizationStateCreateInfo r{};
    r.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO; r.polygonMode = VK_POLYGON_MODE_FILL;
    r.cullMode = VK_CULL_MODE_BACK_BIT; r.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE; r.lineWidth = 1.0f;
    CHECK(std::memcmp(&r, &d.rasterization, sizeof r) == 0);
    VkPipelineMultisampleStateCreateInfo m{};
    m.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO; m.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT; m.minSampleShading = 1.0f;
    CHECK(std::memcmp(&m, &d.multisample, sizeof m) == 0);
    VkPipelineDepthStencilStateCreateInfo z{};
    z.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO; z.depthWriteEnable = VK_TRUE;
    z.depthCompareOp = VK_COMPARE_OP_LESS; z.maxDepthBounds = 1.0f;
    for (VkStencilOpState* f : {&z.front, &z.back}) { f->compareMask = 0xFFu; f->writeMask = 0xFFu; f->compareOp = VK_COMPARE_OP_ALWAYS; }
    CHECK(std::memcmp(&z, &d.depthStencil, sizeof z) == 0);
    struct Row { BlendMode mode; VkBool32 on; VkBlendFactor sc, dc, sa, da; };
    const Row rows[] = {
        {BlendMode::Opaque, VK_FALSE, VK_BLEND_FACTOR_ONE, VK_BLEND_FACTOR_ZERO, VK_BLEND_FACTOR_ONE, VK_BLEND_FACTOR_ZERO},
        {BlendMode::AlphaBlend, VK_TRUE, VK_BLEND_FACTOR_SRC_ALPHA, VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA, VK_BLEND_FACTOR_ONE, VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA},
        {BlendMode::Additive, VK_TRUE, VK_BLEND_FACTOR_ONE, VK_BLEND_FACTOR_ONE, VK_BLEND_FACTOR_ONE, VK_BLEND_FACTOR_ONE},
        {BlendMode::PremultipliedAlpha, VK_TRUE, VK_BLEND_FACTOR_ONE, VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA, VK_BLEND_FACTOR_ONE, VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA},
    };
    for (const Row& row : rows)
    {
        const VkPipelineColorBlendAttachmentState s = BlendStateFor(row.mode);
        CHECK(s.blendEnable == row.on && s.srcColorBlendFactor == row.sc && s.dstColorBlendFactor == row.dc);
        CHECK(s.srcAlphaBlendFactor == row.sa && s.dstAlphaBlendFactor == row.da);
        CHECK(s.colorBlendOp == VK_BLEND_OP_ADD && s.alphaBlendOp == VK_BLEND_OP_ADD);
        CHECK(s.colorWriteMask == (VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT));
    }
    // red at alpha 0.5 over blue: 0.5 x 255 = 127.5, about 0x80 each (arithmetic; Step 24's GPU test measures it)
    CHECK(0.5 * 255 > 0x7F && 0.5 * 255 < 0x80);
}

// =====================================================================================================================
// Step 13: the assembly
TRACE(step13_assembly)
{
    GraphicsPipelineDesc desc;
    desc.stages.resize(2);                          // two stages, each with the entry point "main"
    desc.stages[0].stage = ShaderStage::Vertex;
    desc.stages[1].stage = ShaderStage::Fragment;
    desc.stages[1].entryPoint = "fs";
    desc.colorAttachments.push_back({VK_FORMAT_B8G8R8A8_SRGB, BlendStateFor(BlendMode::Opaque)});
    const VkShaderModule modules[] = {FakeModule(1), FakeModule(2)};
    GraphicsPipelineAssembly out;
    AssembleGraphicsPipeline(desc, modules, VK_NULL_HANDLE, out);
        // out.info: stageCount 2; pStages[0] VERTEX_BIT, module 1; pStages[1] FRAGMENT_BIT, module 2, pName "fs"
        //   both pSpecializationInfo null: no constants
        // out.info.pColorBlendState: 1 attachment; out.rendering: 1 colour format, B8G8R8A8_SRGB
        // out.info.pNext: &out.rendering; out.info.pTessellationState: null, no control points
        // out.info.pDynamicState: 2 states, the viewport and the scissor
    const VkGraphicsPipelineCreateInfo& i = out.info;                             //~
    CHECK(i.stageCount == 2 && i.pStages == out.stages.data());
    CHECK(desc.stages[0].entryPoint == "main" && std::string(i.pStages[0].pName) == "main");
    CHECK(i.pStages[0].pSpecializationInfo == nullptr && i.pStages[1].pSpecializationInfo == nullptr);
    CHECK(i.pStages[0].stage == VK_SHADER_STAGE_VERTEX_BIT && i.pStages[0].module == FakeModule(1));
    CHECK(i.pStages[1].stage == VK_SHADER_STAGE_FRAGMENT_BIT && i.pStages[1].module == FakeModule(2));
    CHECK(std::string(i.pStages[1].pName) == "fs" && i.pStages[1].pName == desc.stages[1].entryPoint.c_str());
    CHECK(i.pColorBlendState == &out.colorBlend && out.colorBlend.attachmentCount == 1);
    CHECK(out.rendering.colorAttachmentCount == 1 && out.rendering.pColorAttachmentFormats[0] == VK_FORMAT_B8G8R8A8_SRGB);
    CHECK(i.pNext == &out.rendering && i.pTessellationState == nullptr);
    WRONG("tess_always", i.pTessellationState != nullptr && i.pTessellationState->patchControlPoints == 0);
    CHECK(i.pDynamicState->dynamicStateCount == 2 && i.pDynamicState->pDynamicStates[0] == VK_DYNAMIC_STATE_VIEWPORT &&
          i.pDynamicState->pDynamicStates[1] == VK_DYNAMIC_STATE_SCISSOR);
}

// Step 13: the table, the slots, the DERIVATIVE flag
TRACE(byhand_step13)
{
    VkPipelineRobustnessCreateInfoEXT robust{};
    robust.sType = VK_STRUCTURE_TYPE_PIPELINE_ROBUSTNESS_CREATE_INFO_EXT;
    Specialization vs, fs;
    vs.entries = {{1u, 0u, 4u}}; vs.data = {9u};
    fs.entries = {{0u, 0u, 4u}}; fs.data = {7u};
    GraphicsPipelineBuilder b;
    b.AddShader("a.vert").AddShader("a.frag").AddColorAttachment(VK_FORMAT_B8G8R8A8_SRGB)
     .SetSpecialization(ShaderStage::Vertex, vs).SetSpecialization(ShaderStage::Fragment, fs)
     .AddVertexBinding(0u, 32u, VK_VERTEX_INPUT_RATE_INSTANCE).AddVertexAttribute(0u, 0u, VK_FORMAT_R32G32B32_SFLOAT, 0u)
     .SetTopology(VK_PRIMITIVE_TOPOLOGY_LINE_STRIP).SetPrimitiveRestart(true).SetViewportCount(4u)
     .SetPatchControlPoints(3u).SetDepthFormat(VK_FORMAT_D32_SFLOAT).SetStencilFormat(VK_FORMAT_S8_UINT).SetViewMask(0x3u)
     .AddExtensionStruct(&robust).SetBasePipeline(reinterpret_cast<VkPipeline>(uintptr_t{0x77}))
     .SetLogicOp(true, VK_LOGIC_OP_XOR).SetBlendConstants(0.1f, 0.2f, 0.3f, 0.4f).SetSampleMask(0x5u);
    GraphicsPipelineAssembly a;
    AssembleGraphicsPipeline(b.Desc(), {}, FakeLayout(0x88), a);
    const auto& d = b.Desc();
    CHECK(a.info.pStages[0].module == VK_NULL_HANDLE && a.info.pStages[1].module == VK_NULL_HANDLE);
    const auto inSlots = [&](const VkSpecializationInfo* p) {
        return std::any_of(a.specializations.begin(), a.specializations.end(), [&](const VkSpecializationInfo& x) { return &x == p; }); };
    CHECK(inSlots(a.info.pStages[0].pSpecializationInfo) && inSlots(a.info.pStages[1].pSpecializationInfo));
    CHECK(a.info.pStages[0].pSpecializationInfo->pData == vs.data.data() && a.info.pStages[1].pSpecializationInfo->pData == fs.data.data());
    WRONG("spec_pushed_back", !inSlots(a.info.pStages[0].pSpecializationInfo));
    CHECK(a.info.pVertexInputState->vertexBindingDescriptionCount == 1 && a.info.pVertexInputState->pVertexBindingDescriptions == d.vertexBindings.data());
    CHECK(a.info.pVertexInputState->pVertexAttributeDescriptions == d.vertexAttributes.data());
    CHECK(a.info.pInputAssemblyState->topology == VK_PRIMITIVE_TOPOLOGY_LINE_STRIP && a.info.pInputAssemblyState->primitiveRestartEnable == VK_TRUE);
    CHECK(a.info.pTessellationState != nullptr && a.info.pTessellationState->patchControlPoints == 3u);
    CHECK(a.info.pViewportState->viewportCount == 4u && a.info.pViewportState->scissorCount == 4u && a.info.pViewportState->pViewports == nullptr);
    CHECK(a.info.pMultisampleState->pSampleMask == &d.sampleMask && *a.info.pMultisampleState->pSampleMask == 0x5u);
    CHECK(a.info.pColorBlendState->logicOpEnable == VK_TRUE && a.info.pColorBlendState->logicOp == VK_LOGIC_OP_XOR);
    CHECK(a.info.pColorBlendState->pAttachments == a.blendAttachments.data() && a.info.pColorBlendState->blendConstants[3] == 0.4f);
    CHECK(a.rendering.pNext == &robust && a.rendering.viewMask == 0x3u && a.rendering.depthAttachmentFormat == VK_FORMAT_D32_SFLOAT);
    CHECK(a.rendering.stencilAttachmentFormat == VK_FORMAT_S8_UINT && a.rendering.pColorAttachmentFormats == a.colorFormats.data());
    CHECK(a.info.layout == FakeLayout(0x88) && a.info.basePipelineIndex == -1);
    CHECK(a.info.flags == VK_PIPELINE_CREATE_DERIVATIVE_BIT && a.info.basePipelineHandle == reinterpret_cast<VkPipeline>(uintptr_t{0x77}));
    // no base: no flag
    GraphicsPipelineAssembly n;
    AssembleGraphicsPipeline(GraphicsPipelineBuilder().AddShader("a.vert").Desc(), {}, VK_NULL_HANDLE, n);
    CHECK(n.info.flags == 0u && n.info.pTessellationState == nullptr);
}

// =====================================================================================================================
// Step 14: shaders into the description
TRACE(step14_shaders)
{
    Captured log;                                                                                  //~
    const Result<ShaderCode> code = CompileGlsl(kOkFrag, ShaderStage::Fragment, "C:/frg-lesson21/ok.frag");        //~
    GraphicsPipelineBuilder b;
    b.AddShader("a/b.vert");                                // stages: Vertex, file "a/b.vert", entry "main"
    b.AddShader(*code).SetEntryPoint("fs_main");            // and Fragment, code's 183 words, entry "fs_main"
                                                            //   the Vertex stage's entry is still "main"
    b.AddShader(FakeModule(0x10), ShaderStage::Geometry);   // and Geometry, module 0x10, entry "main"
    const std::vector<ShaderStageDesc>& stages = b.Desc().stages;   // 3 stages, in that order
    CHECK(stages.size() == 3 && stages[0].stage == ShaderStage::Vertex && stages[0].file == std::filesystem::path("a/b.vert"));
    CHECK(stages[0].entryPoint == "main" && stages[0].spirv.empty() && stages[0].module == VK_NULL_HANDLE);
    WRONG("entry_first_stage", stages[0].entryPoint == "fs_main" && stages[1].entryPoint == "main");
    CHECK(stages[1].stage == ShaderStage::Fragment && stages[1].spirv == code->spirv && stages[1].spirv.size() == 183 && stages[1].entryPoint == "fs_main");
    CHECK(stages[2].stage == ShaderStage::Geometry && stages[2].module == FakeModule(0x10) && stages[2].entryPoint == "main");
}

TRACE(step14_asserts)
{
    Captured log;                                                                 //~
    int assertions = 0;
    std::string last;
    SetAssertHandler([&](const AssertionInfo& info) { ++assertions; last = info.message; });
    GraphicsPipelineBuilder bad;
    bad.AddShader("x.frag").AddShader("y.frag");   // assertions 1, last "a Fragment shader was added twice"
                                                   // 1 stage: x.frag
    CHECK(assertions == 1 && last == "a Fragment shader was added twice");
    CHECK(bad.Desc().stages.size() == 1 && bad.Desc().stages[0].file == std::filesystem::path("x.frag"));
    WRONG("addstage_carries_on", bad.Desc().stages.size() == 2);
    bad.AddShader("common.glsl");                  // assertions 2, last
                                                   //   "common.glsl: the extension names no shader stage: give the stage"
                                                   // still 1 stage
    CHECK(assertions == 2 && last == "common.glsl: the extension names no shader stage: give the stage" && bad.Desc().stages.size() == 1);
    GraphicsPipelineBuilder early;
    early.SetEntryPoint("vs_main");                // assertions 3, last "SetEntryPoint called before any shader was added"
                                                   // no stages
    CHECK(assertions == 3 && last == "SetEntryPoint called before any shader was added" && early.Desc().stages.empty());
    SetAssertHandler(nullptr);
    CHECK(log.Count(LogLevel::Critical) == 3);
}

TRACE(byhand_step14)
{
    Captured log;
    int assertions = 0;
    std::string last;
    SetAssertHandler([&](const AssertionInfo& info) { ++assertions; last = info.message; });
    Specialization spec;
    spec.entries = {{0u, 0u, 4u}};
    spec.data = {1u};
    GraphicsPipelineBuilder absent;
    absent.AddShader("a.vert").SetSpecialization(ShaderStage::Fragment, spec);
    CHECK(assertions == 1 && last == "SetSpecialization for a Fragment stage the pipeline does not have");
    CHECK(absent.Desc().stages.size() == 1 && absent.Desc().stages[0].specialization == nullptr);
    GraphicsPipelineBuilder present;
    present.AddShader("a.vert").AddShader("a.frag").SetSpecialization(ShaderStage::Fragment, spec).SetPatchControlPoints(3u);
    CHECK(present.Desc().stages[1].specialization == &spec && present.Desc().patchControlPoints == 3u && assertions == 1);
    const ShaderDefine green[] = {{"GREEN", "1.0"}};
    GraphicsPipelineBuilder withDefines;
    withDefines.AddShader("a.frag", ShaderStage::Fragment, {green[0]});
    CHECK(withDefines.Desc().stages[0].defines.size() == 1 && withDefines.Desc().stages[0].defines[0].name == "GREEN");
    ShaderCode empty;
    GraphicsPipelineBuilder withEmpty;
    withEmpty.AddShader(empty);
    CHECK(withEmpty.Desc().stages.size() == 1 && withEmpty.Desc().stages[0].spirv.empty());
    SetAssertHandler(nullptr);
}

// =====================================================================================================================
// Step 15: colour
TRACE(step15_add)
{
    GraphicsPipelineBuilder b;
    b.AddColorAttachment(VK_FORMAT_R8G8B8A8_UNORM, BlendMode::AlphaBlend);
                                                   // 0: R8G8B8A8_UNORM, AlphaBlend's state
    b.AddColorAttachment(VK_FORMAT_R16G16B16A16_SFLOAT, BlendMode::Additive);
                                                   // 1: R16G16B16A16_SFLOAT, Additive's state
    CHECK(b.Desc().colorAttachments.size() == 2 && b.Desc().colorAttachments[0].format == VK_FORMAT_R8G8B8A8_UNORM);
    CHECK(b.Desc().colorAttachments[0].blend.srcColorBlendFactor == VK_BLEND_FACTOR_SRC_ALPHA && b.Desc().colorAttachments[1].blend.dstColorBlendFactor == VK_BLEND_FACTOR_ONE);
    b.SetColorFormat(VK_FORMAT_B8G8R8A8_SRGB);     // only one now: 0: B8G8R8A8_SRGB, Opaque's state
    CHECK(b.Desc().colorAttachments.size() == 1 && b.Desc().colorAttachments[0].format == VK_FORMAT_B8G8R8A8_SRGB);
    CHECK(b.Desc().colorAttachments[0].blend.blendEnable == VK_FALSE);
    WRONG("colorformat_adds", b.Desc().colorAttachments.size() == 3);
    VkPipelineColorBlendAttachmentState mine = BlendStateFor(BlendMode::Opaque);
    mine.colorWriteMask = VK_COLOR_COMPONENT_R_BIT;
    b.AddColorAttachment(VK_FORMAT_R8_UNORM, mine);   // 1: R8_UNORM, your state as it is
    CHECK(b.Desc().colorAttachments.size() == 2 && b.Desc().colorAttachments[1].format == VK_FORMAT_R8_UNORM);
    CHECK(std::memcmp(&b.Desc().colorAttachments[1].blend, &mine, sizeof mine) == 0);
}

TRACE(step15_index)
{
    Captured log;                                                                 //~
    GraphicsPipelineBuilder b;
    b.AddColorAttachment(VK_FORMAT_R8G8B8A8_UNORM).AddColorAttachment(VK_FORMAT_R16G16B16A16_SFLOAT);
                                                   // 0 and 1, both Opaque: blending off, all four channels
    b.SetColorWriteMask(1u, VK_COLOR_COMPONENT_R_BIT);   // 1 writes R alone
    CHECK(b.Desc().colorAttachments[1].blend.colorWriteMask == VK_COLOR_COMPONENT_R_BIT);
    CHECK(b.Desc().colorAttachments[0].blend.colorWriteMask == BlendStateFor(BlendMode::Opaque).colorWriteMask);
    b.SetBlendEquation(0u, VK_BLEND_FACTOR_ONE, VK_BLEND_FACTOR_ONE, VK_BLEND_OP_MAX,
                       VK_BLEND_FACTOR_ZERO, VK_BLEND_FACTOR_ONE, VK_BLEND_OP_ADD);
                                                   // 0: blending on; colour: MAX of ONE and ONE;
                                                   //    alpha: ADD of ZERO and ONE
    const auto& e = b.Desc().colorAttachments[0].blend;                           //~
    CHECK(e.blendEnable == VK_TRUE && e.srcColorBlendFactor == VK_BLEND_FACTOR_ONE && e.dstColorBlendFactor == VK_BLEND_FACTOR_ONE);
    CHECK(e.colorBlendOp == VK_BLEND_OP_MAX && e.srcAlphaBlendFactor == VK_BLEND_FACTOR_ZERO && e.dstAlphaBlendFactor == VK_BLEND_FACTOR_ONE && e.alphaBlendOp == VK_BLEND_OP_ADD);
    WRONG("equation_leaves_blending", e.blendEnable == VK_FALSE);
    int assertions = 0;
    SetAssertHandler([&](const AssertionInfo&) { ++assertions; });   // each assertion adds 1 to assertions
    GraphicsPipelineBuilder one;
    one.SetColorFormat(VK_FORMAT_B8G8R8A8_SRGB);              // only attachment 0
    one.SetColorWriteMask(1u, VK_COLOR_COMPONENT_R_BIT);      // assertions 1: "SetColorWriteMask for attachment 1,
                                                              //   which was not added"; attachment 0 as it was
    CHECK(assertions == 1 && log.Has("SetColorWriteMask for attachment 1, which was not added"));
    CHECK(one.Desc().colorAttachments.size() == 1 && one.Desc().colorAttachments[0].blend.colorWriteMask == BlendStateFor(BlendMode::Opaque).colorWriteMask);
    SetAssertHandler(nullptr);
}

TRACE(byhand_step15)
{
    Captured log;
    int assertions = 0;
    SetAssertHandler([&](const AssertionInfo&) { ++assertions; });
    GraphicsPipelineBuilder one;
    one.SetColorFormat(VK_FORMAT_B8G8R8A8_SRGB);
    one.SetColorWriteMask(1u, VK_COLOR_COMPONENT_R_BIT)
       .SetBlendEquation(1u, VK_BLEND_FACTOR_ONE, VK_BLEND_FACTOR_ONE, VK_BLEND_OP_MAX, VK_BLEND_FACTOR_ZERO, VK_BLEND_FACTOR_ONE, VK_BLEND_OP_ADD);
    CHECK(assertions == 2 && log.Has("SetBlendEquation for attachment 1, which was not added"));
    CHECK(one.Desc().colorAttachments.size() == 1);
    const VkPipelineColorBlendAttachmentState opaque = BlendStateFor(BlendMode::Opaque);
    CHECK(std::memcmp(&one.Desc().colorAttachments[0].blend, &opaque, sizeof opaque) == 0);
    SetAssertHandler(nullptr);
    // By hand 1: SetColorFormat on one attachment leaves one
    GraphicsPipelineBuilder two;
    two.AddColorAttachment(VK_FORMAT_R8_UNORM).SetColorFormat(VK_FORMAT_B8G8R8A8_SRGB);
    CHECK(two.Desc().colorAttachments.size() == 1);
    WRONG("colorformat_adds", two.Desc().colorAttachments.size() == 2);
    // By hand 3: an equation on an Opaque attachment turns blending on
    GraphicsPipelineBuilder three;
    three.AddColorAttachment(VK_FORMAT_R8_UNORM)
         .SetBlendEquation(0u, VK_BLEND_FACTOR_ONE, VK_BLEND_FACTOR_ONE, VK_BLEND_OP_ADD, VK_BLEND_FACTOR_ONE, VK_BLEND_FACTOR_ONE, VK_BLEND_OP_ADD);
    CHECK(three.Desc().colorAttachments[0].blend.blendEnable == VK_TRUE);
}

TRACE(step15_store)
{
    GraphicsPipelineBuilder b;
    b.SetLogicOp(true, VK_LOGIC_OP_XOR);           // logicOpEnable true, logicOp XOR
    CHECK(b.Desc().logicOpEnable && b.Desc().logicOp == VK_LOGIC_OP_XOR);
    b.SetBlendConstants(0.1f, 0.2f, 0.3f, 0.4f);   // blendConstants 0.1, 0.2, 0.3, 0.4
    CHECK(b.Desc().blendConstants[0] == 0.1f && b.Desc().blendConstants[1] == 0.2f && b.Desc().blendConstants[2] == 0.3f && b.Desc().blendConstants[3] == 0.4f);
    b.SetViewMask(0x3u);                           // viewMask 0x3: views 0 and 1
    CHECK(b.Desc().viewMask == 0x3u);
}

// =====================================================================================================================
// Step 16: vertex input
TRACE(step16_vertex)
{
    GraphicsPipelineBuilder b;
    b.AddVertexBinding(0u, 32u, VK_VERTEX_INPUT_RATE_INSTANCE);     // binding 0: stride 32, per instance
    CHECK(b.Desc().vertexBindings.size() == 1 && b.Desc().vertexBindings[0].binding == 0 && b.Desc().vertexBindings[0].stride == 32 &&
          b.Desc().vertexBindings[0].inputRate == VK_VERTEX_INPUT_RATE_INSTANCE);
    b.AddVertexAttribute(0u, 0u, VK_FORMAT_R32G32B32_SFLOAT, 0u);   // location 0: binding 0, three floats, offset 0
    CHECK(b.Desc().vertexAttributes.size() == 1 && b.Desc().vertexAttributes[0].location == 0 && b.Desc().vertexAttributes[0].binding == 0 &&
          b.Desc().vertexAttributes[0].format == VK_FORMAT_R32G32B32_SFLOAT && b.Desc().vertexAttributes[0].offset == 0);
    b.SetTopology(VK_PRIMITIVE_TOPOLOGY_LINE_STRIP);                // topology LINE_STRIP
    b.SetPrimitiveRestart(true);                                    // primitiveRestart true
    b.SetViewportCount(4u);                                         // viewportCount 4
    CHECK(b.Desc().topology == VK_PRIMITIVE_TOPOLOGY_LINE_STRIP && b.Desc().primitiveRestart && b.Desc().viewportCount == 4u);
    GraphicsPipelineBuilder dflt;                                                 //~
    dflt.AddVertexBinding(1u, 12u);                                               //~
    CHECK(dflt.Desc().vertexBindings[0].inputRate == VK_VERTEX_INPUT_RATE_VERTEX);
}

TRACE(step16_reflect)
{
    std::span<const uint32_t> twoInputs(test21::k_twoinputs_vert);               //~
    Result<ReflectionResult> reflected = ReflectSpirv(twoInputs);
        // inputs: location 0, 2 components; location 1, 3 components
    CHECK(reflected.HasValue() && reflected->inputs.size() == 2);
    CHECK(reflected->inputs[0].location == 0 && reflected->inputs[0].componentCount == 2 && reflected->inputs[1].location == 1 && reflected->inputs[1].componentCount == 3);
    GraphicsPipelineBuilder b;
    b.AddVertexLayoutFromReflection(*reflected, 0u, 20u);
        // binding 0: stride 20, per vertex
        // location 0: R32G32_SFLOAT at offset 0;  location 1: R32G32B32_SFLOAT at offset 8
    const auto& d = b.Desc();                                                     //~
    CHECK(d.vertexBindings.size() == 1 && d.vertexBindings[0].binding == 0 && d.vertexBindings[0].stride == 20 && d.vertexBindings[0].inputRate == VK_VERTEX_INPUT_RATE_VERTEX);
    CHECK(d.vertexAttributes.size() == 2 && d.vertexAttributes[0].location == 0 && d.vertexAttributes[0].format == VK_FORMAT_R32G32_SFLOAT && d.vertexAttributes[0].offset == 0);
    CHECK(d.vertexAttributes[1].location == 1 && d.vertexAttributes[1].format == VK_FORMAT_R32G32B32_SFLOAT && d.vertexAttributes[1].offset == 8 && d.vertexAttributes[1].binding == 0);
    WRONG("offset_components", d.vertexAttributes[1].offset == 2);
}

TRACE(byhand_step16)
{
    ReflectionResult r;
    r.stage = ShaderStage::Vertex;
    ReflectedIoVariable v3; v3.location = 0; v3.componentCount = 3;
    ReflectedIoVariable v2; v2.location = 1; v2.componentCount = 2;
    ReflectedIoVariable v1; v1.location = 2; v1.componentCount = 1;
    r.inputs = {v3, v2, v1};
    GraphicsPipelineBuilder b;
    b.AddVertexLayoutFromReflection(r, 0u, 24u);
    const auto& a = b.Desc().vertexAttributes;
    CHECK(a.size() == 3 && a[0].offset == 0 && a[0].format == VK_FORMAT_R32G32B32_SFLOAT);
    CHECK(a[1].offset == 12 && a[1].format == VK_FORMAT_R32G32_SFLOAT && a[2].offset == 20 && a[2].format == VK_FORMAT_R32_SFLOAT);
    ReflectedIoVariable v4; v4.location = 0; v4.componentCount = 4;
    ReflectionResult r4; r4.inputs = {v4};
    CHECK(GraphicsPipelineBuilder().AddVertexLayoutFromReflection(r4, 0u, 16u).Desc().vertexAttributes[0].format == VK_FORMAT_R32G32B32A32_SFLOAT);
}

// =====================================================================================================================
// Step 17: rasterisation
TRACE(step17_raster)
{
    GraphicsPipelineBuilder b;
    b.SetPolygonMode(PolygonMode::Line);           // polygonMode VK_POLYGON_MODE_LINE
    b.SetCullMode(CullMode::Front);                // cullMode VK_CULL_MODE_FRONT_BIT
    b.SetFrontFace(FrontFace::Clockwise);          // frontFace VK_FRONT_FACE_CLOCKWISE
    b.SetLineWidth(2.0f);                          // lineWidth 2
    b.SetDepthBias(1.25f, 1.75f, 0.5f);            // depthBiasEnable VK_TRUE; constant 1.25, slope 1.75, clamp 0.5
    b.SetDepthClamp(true);                         // depthClampEnable VK_TRUE
    b.SetRasterizerDiscard(true);                  // rasterizerDiscardEnable VK_TRUE: nothing reaches the pixels
    const auto& r = b.Desc().rasterization;                                       //~
    CHECK(r.polygonMode == VK_POLYGON_MODE_LINE && r.cullMode == VK_CULL_MODE_FRONT_BIT && r.frontFace == VK_FRONT_FACE_CLOCKWISE);
    CHECK(r.lineWidth == 2.0f && r.depthBiasEnable == VK_TRUE && r.depthBiasConstantFactor == 1.25f && r.depthBiasSlopeFactor == 1.75f && r.depthBiasClamp == 0.5f);
    CHECK(r.depthClampEnable == VK_TRUE && r.rasterizerDiscardEnable == VK_TRUE);
    VkPipelineRasterizationStateCreateInfo mine{VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO};
    mine.lineWidth = 1.0f;
    b.SetRasterizationState(mine);                 // the whole state is yours: cullMode NONE, lineWidth 1, ...
    CHECK(std::memcmp(&b.Desc().rasterization, &mine, sizeof mine) == 0 && b.Desc().rasterization.cullMode == VK_CULL_MODE_NONE);
}

TRACE(byhand_step17)
{
    CHECK(GraphicsPipelineBuilder().SetDepthBias(1.0f, 1.0f).SetDepthBias(false).Desc().rasterization.depthBiasEnable == VK_FALSE);
    CHECK(GraphicsPipelineBuilder().SetPolygonMode(PolygonMode::Point).Desc().rasterization.polygonMode == VK_POLYGON_MODE_POINT);
    CHECK(GraphicsPipelineBuilder().SetPolygonMode(PolygonMode::Line).SetPolygonMode(PolygonMode::Fill).Desc().rasterization.polygonMode == VK_POLYGON_MODE_FILL);
    CHECK(GraphicsPipelineBuilder().SetCullMode(CullMode::None).Desc().rasterization.cullMode == VK_CULL_MODE_NONE);
    CHECK(GraphicsPipelineBuilder().SetCullMode(CullMode::Back).Desc().rasterization.cullMode == VK_CULL_MODE_BACK_BIT);
    CHECK(GraphicsPipelineBuilder().SetCullMode(CullMode::FrontAndBack).Desc().rasterization.cullMode == VK_CULL_MODE_FRONT_AND_BACK);
    CHECK(GraphicsPipelineBuilder().SetFrontFace(FrontFace::Clockwise).SetFrontFace(FrontFace::CounterClockwise).Desc().rasterization.frontFace == VK_FRONT_FACE_COUNTER_CLOCKWISE);
    CHECK(GraphicsPipelineBuilder().SetDepthBias(true).Desc().rasterization.depthBiasEnable == VK_TRUE);
}

// =====================================================================================================================
// Step 18: multisampling
TRACE(step18_multi)
{
    GraphicsPipelineBuilder b;
    b.SetSampleCount(VK_SAMPLE_COUNT_4_BIT);       // rasterizationSamples 4
    b.SetSampleShading(true, 0.5f);                // sampleShadingEnable VK_TRUE, minSampleShading 0.5
    b.SetSampleMask(0x5u);                         // sampleMask 0x5: samples 0 and 2 may be written
    b.SetAlphaToCoverage(true);                    // alphaToCoverageEnable VK_TRUE
    b.SetAlphaToOne(true);                         // alphaToOneEnable VK_TRUE
    const auto& m = b.Desc().multisample;                                         //~
    CHECK(m.rasterizationSamples == VK_SAMPLE_COUNT_4_BIT && m.sampleShadingEnable == VK_TRUE && m.minSampleShading == 0.5f);
    CHECK(b.Desc().sampleMask == 0x5u && m.alphaToCoverageEnable == VK_TRUE && m.alphaToOneEnable == VK_TRUE && m.pSampleMask == nullptr);
}

TRACE(byhand_step18)
{
    const VkSampleMask yours = 0x1u;
    VkPipelineMultisampleStateCreateInfo state{};
    state.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
    state.rasterizationSamples = VK_SAMPLE_COUNT_2_BIT;
    state.pSampleMask = &yours;
    GraphicsPipelineBuilder b;
    b.SetMultisampleState(state);
    GraphicsPipelineAssembly a;
    AssembleGraphicsPipeline(b.Desc(), {}, VK_NULL_HANDLE, a);
    CHECK(a.info.pMultisampleState->rasterizationSamples == VK_SAMPLE_COUNT_2_BIT);
    CHECK(a.info.pMultisampleState->pSampleMask == &b.Desc().sampleMask && *a.info.pMultisampleState->pSampleMask == 0xFFFFFFFFu);
    b.SetSampleMask(0x3u);
    GraphicsPipelineAssembly c;
    AssembleGraphicsPipeline(b.Desc(), {}, VK_NULL_HANDLE, c);
    CHECK(*c.info.pMultisampleState->pSampleMask == 0x3u);
}

// =====================================================================================================================
// Step 19: depth and stencil
TRACE(step19_depth)
{
    GraphicsPipelineBuilder b;
    b.SetDepthTest(true, VK_COMPARE_OP_GREATER);   // depthTestEnable VK_TRUE, depthCompareOp GREATER
    b.SetDepthWrite(false);                        // depthWriteEnable VK_FALSE
    b.SetDepthBoundsTest(true, 0.25f, 0.75f);      // depthBoundsTestEnable VK_TRUE, from 0.25 to 0.75
    b.SetDepthFormat(VK_FORMAT_D32_SFLOAT);        // depthFormat D32_SFLOAT
    b.SetStencilTest(true);                        // stencilTestEnable VK_TRUE
    b.SetStencilFormat(VK_FORMAT_S8_UINT);         // stencilFormat S8_UINT
    const auto& z = b.Desc().depthStencil;                                        //~
    CHECK(z.depthTestEnable == VK_TRUE && z.depthCompareOp == VK_COMPARE_OP_GREATER && z.depthWriteEnable == VK_FALSE);
    CHECK(z.depthBoundsTestEnable == VK_TRUE && z.minDepthBounds == 0.25f && z.maxDepthBounds == 0.75f && z.stencilTestEnable == VK_TRUE);
    CHECK(b.Desc().depthFormat == VK_FORMAT_D32_SFLOAT && b.Desc().stencilFormat == VK_FORMAT_S8_UINT);
    CHECK(GraphicsPipelineBuilder().SetDepthTest(true).Desc().depthStencil.depthCompareOp == VK_COMPARE_OP_LESS);
    VkPipelineDepthStencilStateCreateInfo whole{VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO};
    whole.depthCompareOp = VK_COMPARE_OP_ALWAYS;
    b.SetDepthStencilState(whole);                 // the whole state is yours: depthCompareOp ALWAYS, the tests off
    CHECK(std::memcmp(&b.Desc().depthStencil, &whole, sizeof whole) == 0);
}

TRACE(step19_stencil)
{
    VkStencilOpState front{};                      // every field 0
    front.passOp = VK_STENCIL_OP_REPLACE;
    front.compareOp = VK_COMPARE_OP_EQUAL;
    VkStencilOpState back{};
    back.passOp = VK_STENCIL_OP_INVERT;
    GraphicsPipelineBuilder b;
    b.SetStencilMasks(0x0Fu, 0xF0u, 7u);           // both faces: compare mask 0x0F, write mask 0xF0, reference 7
    b.SetStencilOps(front, back);                  // front: pass REPLACE, compare EQUAL; back: pass INVERT
                                                   // both faces still: compare mask 0x0F, write mask 0xF0, reference 7
    const auto& z = b.Desc().depthStencil;                                        //~
    CHECK(z.front.passOp == VK_STENCIL_OP_REPLACE && z.front.compareOp == VK_COMPARE_OP_EQUAL && z.back.passOp == VK_STENCIL_OP_INVERT);
    CHECK(z.front.failOp == VK_STENCIL_OP_KEEP && z.back.compareOp == VK_COMPARE_OP_NEVER);
    CHECK(z.front.compareMask == 0x0Fu && z.front.writeMask == 0xF0u && z.front.reference == 7u);
    CHECK(z.back.compareMask == 0x0Fu && z.back.writeMask == 0xF0u && z.back.reference == 7u);
    WRONG("stencilops_whole", z.front.compareMask == 0u);
    WRONG("masks_front_only", z.back.writeMask == 0xFFu);
}

// =====================================================================================================================
// Step 20: the layout, and the rest
TRACE(step20_layout)
{
    const VkPipeline base = reinterpret_cast<VkPipeline>(uintptr_t{0x77});
    VkPipelineRobustnessCreateInfoEXT robust{VK_STRUCTURE_TYPE_PIPELINE_ROBUSTNESS_CREATE_INFO_EXT};
    GraphicsPipelineBuilder b;
    b.AddPushConstantRange(VK_SHADER_STAGE_FRAGMENT_BIT, 0u, 16u);   // one range: fragment, 16 bytes at offset 0
    CHECK(b.Desc().pushConstants.size() == 1 && b.Desc().pushConstants[0].stageFlags == VK_SHADER_STAGE_FRAGMENT_BIT &&
          b.Desc().pushConstants[0].offset == 0 && b.Desc().pushConstants[0].size == 16);
    b.AddDynamicState(VK_DYNAMIC_STATE_LINE_WIDTH);                  // viewport, scissor, line width
    CHECK(b.Desc().dynamicStates.size() == 3 && b.Desc().dynamicStates[2] == VK_DYNAMIC_STATE_LINE_WIDTH);
    b.AddDynamicState(VK_DYNAMIC_STATE_VIEWPORT);                    // the same three: the viewport is there already
    CHECK(b.Desc().dynamicStates.size() == 3);
    b.AddFlags(VK_PIPELINE_CREATE_DISABLE_OPTIMIZATION_BIT);         // flags DISABLE_OPTIMIZATION
    CHECK(b.Desc().flags == VK_PIPELINE_CREATE_DISABLE_OPTIMIZATION_BIT);
    b.SetBasePipeline(base);                                         // basePipeline base; flags as they were
    CHECK(b.Desc().basePipeline == base && b.Desc().flags == VK_PIPELINE_CREATE_DISABLE_OPTIMIZATION_BIT);
    b.SetDebugName("sky");                                           // debugName "sky"
    b.AddExtensionStruct(&robust);                                   // extensionStructs: &robust
    CHECK(b.Desc().debugName == "sky" && b.Desc().extensionStructs.size() == 1 && b.Desc().extensionStructs[0] == &robust);
    b.SetLayout(FakeLayout(0x88));                                   // layout 0x88: Build will make none
    CHECK(b.Desc().layout == FakeLayout(0x88));
    b.AddFlags(VK_PIPELINE_CREATE_ALLOW_DERIVATIVES_BIT);            // flags DISABLE_OPTIMIZATION | ALLOW_DERIVATIVES
    CHECK(b.Desc().flags == (VK_PIPELINE_CREATE_DISABLE_OPTIMIZATION_BIT | VK_PIPELINE_CREATE_ALLOW_DERIVATIVES_BIT));
}

TRACE(step20_reflect)
{
    std::span<const uint32_t> pushFrag(test21::k_push_frag);                      //~
    Result<ReflectionResult> frag = ReflectSpirv(pushFrag);   // stage Fragment, pushConstantSize 16
    CHECK(frag.HasValue() && frag->stage == ShaderStage::Fragment && frag->pushConstantSize == 16u);
    ReflectionResult asVertex = *frag;
    asVertex.stage = ShaderStage::Vertex;
    GraphicsPipelineBuilder b;
    b.AddLayoutFromReflection(*frag);              // one range: fragment, 16 bytes at offset 0
    CHECK(b.Desc().pushConstants.size() == 1 && b.Desc().pushConstants[0].stageFlags == VK_SHADER_STAGE_FRAGMENT_BIT && b.Desc().pushConstants[0].size == 16);
    b.AddLayoutFromReflection(asVertex);           // still one range: vertex and fragment, 16 bytes at offset 0
    CHECK(b.Desc().pushConstants.size() == 1 && b.Desc().pushConstants[0].offset == 0 && b.Desc().pushConstants[0].size == 16);
    CHECK(b.Desc().pushConstants[0].stageFlags == (VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT));
    WRONG("push_never_merged", b.Desc().pushConstants.size() == 2);
}

TRACE(byhand_step20)
{
    ReflectionResult frag; frag.stage = ShaderStage::Fragment; frag.pushConstantSize = 16u;
    ReflectionResult vert; vert.stage = ShaderStage::Vertex; vert.pushConstantSize = 8u;
    GraphicsPipelineBuilder b;
    b.AddLayoutFromReflection(frag).AddLayoutFromReflection(vert);
    const auto& p = b.Desc().pushConstants;
    CHECK(p.size() == 2 && p[0].stageFlags == VK_SHADER_STAGE_FRAGMENT_BIT && p[0].size == 16u && p[1].stageFlags == VK_SHADER_STAGE_VERTEX_BIT && p[1].size == 8u);
    CHECK(p[1].offset == 0u);
    ReflectionResult none; none.stage = ShaderStage::Vertex; none.pushConstantSize = 0u;
    CHECK(GraphicsPipelineBuilder().AddLayoutFromReflection(none).Desc().pushConstants.empty());
    CHECK(GraphicsPipelineBuilder().AddDynamicState(VK_DYNAMIC_STATE_VIEWPORT).Desc().dynamicStates.size() == 2);
}

// =====================================================================================================================
// Step 21: the checks
TRACE(step21_validate)
{
    std::vector<std::string> none = GraphicsPipelineBuilder().Validate();
        // 2 messages: "no vertex shader stage was set", and
        //   "no colour attachment was added, and no depth or stencil format was set: the pipeline would write nothing"
    CHECK(none.size() == 2 && none[0] == "no vertex shader stage was set");
    CHECK(none[1] == "no colour attachment was added, and no depth or stencil format was set: the pipeline would write nothing");
    GraphicsPipelineBuilder complete;
    complete.AddShader("shaders/lit.vert").AddShader("shaders/lit.frag").AddColorAttachment(VK_FORMAT_B8G8R8A8_SRGB);
    std::vector<std::string> ready = complete.Validate();   // empty: ready to build
    CHECK(ready.empty());
}

static GraphicsPipelineBuilder Complete()
{
    GraphicsPipelineBuilder b;
    b.AddShader("shaders/lit.vert").AddShader("shaders/lit.frag").AddColorAttachment(VK_FORMAT_B8G8R8A8_SRGB);
    return b;
}
static bool Only(const std::vector<std::string>& v, const std::string& text) { return v.size() == 1 && v[0] == text; }

TRACE(byhand_step21)
{
    auto noFrag = GraphicsPipelineBuilder().AddShader("lit.vert").AddColorAttachment(VK_FORMAT_B8G8R8A8_SRGB).Validate();
    CHECK(Only(noFrag, "no fragment shader stage was set"));
    CHECK(GraphicsPipelineBuilder().AddShader("shadow.vert").SetDepthFormat(VK_FORMAT_D32_SFLOAT).SetDepthTest(true).Validate().empty());
    CHECK(GraphicsPipelineBuilder().AddShader("m.mesh").AddShader("m.frag").AddColorAttachment(VK_FORMAT_R8G8B8A8_UNORM).Validate().empty());
    ShaderCode failedLoad;
    CHECK(Only(GraphicsPipelineBuilder().AddShader(failedLoad).AddShader("m.frag").AddColorAttachment(VK_FORMAT_R8G8B8A8_UNORM).Validate(),
               "the Vertex shader has 0 sources: give exactly one"));
    CHECK(Only(GraphicsPipelineBuilder().AddShader(std::span<const uint32_t>{}, ShaderStage::Vertex).AddShader("m.frag").AddColorAttachment(VK_FORMAT_R8G8B8A8_UNORM).Validate(),
               "the Vertex shader has 0 sources: give exactly one"));
    CHECK(Only(GraphicsPipelineBuilder().AddShader(VK_NULL_HANDLE, ShaderStage::Vertex).AddShader("m.frag").AddColorAttachment(VK_FORMAT_R8G8B8A8_UNORM).Validate(),
               "the Vertex shader has 0 sources: give exactly one"));
    CHECK(Only(Complete().AddShader("t.tesc").AddShader("t.tese").Validate(), "tessellation shaders without patch control points"));
    CHECK(Only(Complete().SetPatchControlPoints(3u).Validate(), "patch control points without tessellation shaders"));
    CHECK(Only(Complete().AddFlags(VK_PIPELINE_CREATE_DERIVATIVE_BIT).Validate(), "the DERIVATIVE flag was given with no base pipeline: SetBasePipeline adds the flag itself"));
    CHECK(Only(Complete().SetDepthTest(true).Validate(), "depth testing is on but no depth format was set"));
    CHECK(Only(Complete().SetStencilTest(true).Validate(), "stencil testing is on but no stencil format was set"));
    CHECK(Only(Complete().AddVertexBinding(0u, 32u).AddVertexAttribute(0u, 7u, VK_FORMAT_R32G32B32_SFLOAT, 0u).Validate(),
               "vertex attribute at location 0 refers to binding 7, which was not added"));
    CHECK(Only(Complete().AddVertexBinding(0u, 12u).AddVertexBinding(1u, 12u).AddVertexAttribute(0u, 0u, VK_FORMAT_R32G32B32_SFLOAT, 0u)
                   .AddVertexAttribute(0u, 1u, VK_FORMAT_R32G32_SFLOAT, 0u).Validate(), "two vertex attributes share location 0"));
    CHECK(Only(Complete().AddPushConstantRange(VK_SHADER_STAGE_VERTEX_BIT, 0u, 256u).Validate(), "a push-constant range ends at byte 256, beyond the 128 every device guarantees"));
    CHECK(Complete().AddPushConstantRange(VK_SHADER_STAGE_VERTEX_BIT, 0u, 128u).Validate().empty());
    CHECK(Only(Complete().SetLayout(FakeLayout(1)).AddPushConstantRange(VK_SHADER_STAGE_VERTEX_BIT, 0u, 16u).Validate(),
               "SetLayout was given, so the descriptor set layouts and push-constant ranges added would be ignored"));
    // By hand 1: the wrap
    const auto wraps = Complete().AddPushConstantRange(VK_SHADER_STAGE_VERTEX_BIT, 0xFFFFFFF0u, 0x20u).Validate();
    CHECK(uint32_t(0xFFFFFFF0u + 0x20u) == 16u && uint64_t(0xFFFFFFF0u) + 0x20u == 4294967312ull);
    CHECK(Only(wraps, "a push-constant range ends at byte 4294967312, beyond the 128 every device guarantees"));
    WRONG("push_sum_32", wraps.empty());
    // By hand 2: a description with no shaders, the depth test and its format: no message says "depth"
    for (const std::string& m : GraphicsPipelineBuilder().SetColorFormat(VK_FORMAT_B8G8R8A8_UNORM).SetDepthTest(true).SetDepthFormat(VK_FORMAT_D32_SFLOAT).Validate())
        CHECK(m.find("depth") == std::string::npos && m.find("push") == std::string::npos);
    // By hand 3: a version that counts only the words: the complete description, its two stages files
    const auto filesOnly = Complete().Validate();
    CHECK(filesOnly.empty());
    WRONG("sources_words_only", filesOnly.size() == 2 && filesOnly[0] == "the Vertex shader has 0 sources: give exactly one" &&
                                filesOnly[1] == "the Fragment shader has 0 sources: give exactly one");
}

// =====================================================================================================================
// Step 22: the log line and the hash
TRACE(step22_describe)
{
    GraphicsPipelineBuilder b;
    b.AddShader("shaders/lit.vert").AddShader("shaders/lit.frag").AddColorAttachment(VK_FORMAT_B8G8R8A8_SRGB);
    std::string first = DescribePipeline(b.Desc());    // "2 stages, 1 colour attachment"
    CHECK(first == "2 stages, 1 colour attachment");
    b.SetDepthTest(true).SetDepthFormat(VK_FORMAT_D32_SFLOAT);
    std::string second = DescribePipeline(b.Desc());   // "2 stages, 1 colour attachment, depth test LESS"
    CHECK(second == "2 stages, 1 colour attachment, depth test LESS");
    b.SetDepthTest(false).AddColorAttachment(VK_FORMAT_R8_UNORM).SetStencilTest(true).SetSampleCount(VK_SAMPLE_COUNT_4_BIT);
    std::string third = DescribePipeline(b.Desc());    // "2 stages, 2 colour attachments, stencil test, 4x multisampled"
    CHECK(third == "2 stages, 2 colour attachments, stencil test, 4x multisampled");
}

TRACE(byhand_step22_describe)
{
    CHECK(DescribePipeline(GraphicsPipelineBuilder().AddShader("a.vert").Desc()) == "1 stage, 0 colour attachments");
    const std::pair<VkCompareOp, const char*> names[] = {
        {VK_COMPARE_OP_NEVER, "NEVER"}, {VK_COMPARE_OP_LESS, "LESS"}, {VK_COMPARE_OP_EQUAL, "EQUAL"},
        {VK_COMPARE_OP_LESS_OR_EQUAL, "LESS_OR_EQUAL"}, {VK_COMPARE_OP_GREATER, "GREATER"}, {VK_COMPARE_OP_NOT_EQUAL, "NOT_EQUAL"},
        {VK_COMPARE_OP_GREATER_OR_EQUAL, "GREATER_OR_EQUAL"}, {VK_COMPARE_OP_ALWAYS, "ALWAYS"}};
    for (const auto& [op, name] : names)
        CHECK(DescribePipeline(GraphicsPipelineBuilder().SetDepthTest(true, op).Desc()) == std::string("0 stages, 0 colour attachments, depth test ") + name);
}

TRACE(step22_hash)
{
    GraphicsPipelineBuilder one, two;
    one.AddShader("shaders/lit.vert").AddShader("shaders/lit.frag").AddColorAttachment(VK_FORMAT_B8G8R8A8_SRGB);
    two.AddShader("shaders/lit.frag").AddShader("shaders/lit.vert").AddColorAttachment(VK_FORMAT_B8G8R8A8_SRGB);
    bool same = one.Hash() == two.Hash();          // true: the stages are taken in order of stage
    CHECK(same);
    two.SetCullMode(CullMode::None);
    bool still = one.Hash() == two.Hash();         // false: culling is part of the pipeline
    CHECK(!still);
    two.Reset();
    bool fresh = two.Hash() == GraphicsPipelineBuilder().Hash();   // true: Reset gives a new description
    CHECK(fresh);
}

TRACE(byhand_step22)
{
    const uint64_t quarter = Complete().SetBlendConstants(0.25f, 0.0f, 0.0f, 0.0f).Hash();
    const uint64_t threeQuarters = Complete().SetBlendConstants(0.75f, 0.0f, 0.0f, 0.0f).Hash();
    CHECK(quarter != threeQuarters);
    WRONG("floats_truncated", quarter == threeQuarters);
    CHECK(0.0f == -0.0f);
    CHECK(Complete().SetBlendConstants(0.0f, 0.0f, 0.0f, 0.0f).Hash() != Complete().SetBlendConstants(-0.0f, 0.0f, 0.0f, 0.0f).Hash());
    Specialization a, b;
    a.entries = b.entries = {{0u, 0u, 4u}};
    a.data = {1u}; b.data = {2u};
    CHECK(Complete().SetSpecialization(ShaderStage::Fragment, a).Hash() != Complete().SetSpecialization(ShaderStage::Fragment, b).Hash());
    CHECK(Complete().SetDebugName("sky").Hash() == Complete().Hash());
    // the depth-stencil state's flags (VK_EXT_rasterization_order_attachment_access, which this lavapipe offers)
    VkPipelineDepthStencilStateCreateInfo ordered = Complete().Desc().depthStencil;
    ordered.flags = VK_PIPELINE_DEPTH_STENCIL_STATE_CREATE_RASTERIZATION_ORDER_ATTACHMENT_DEPTH_ACCESS_BIT_EXT;
    const uint64_t withFlag = Complete().SetDepthStencilState(ordered).Hash();
    CHECK(withFlag != Complete().Hash());
    WRONG("flags_not_mixed", withFlag == Complete().Hash());
    // the attributes of Step 6's figure, in both orders
    const auto attributes = [](uint32_t first, uint32_t second) {
        return Complete().AddVertexBinding(0u, 24u).AddVertexAttribute(first, 0u, VK_FORMAT_R32G32B32_SFLOAT, first * 12u)
                         .AddVertexAttribute(second, 0u, VK_FORMAT_R32G32B32_SFLOAT, second * 12u).Hash(); };
    CHECK(attributes(0u, 1u) == attributes(1u, 0u));
    // a structure on a pNext chain is not seen
    VkPipelineRobustnessCreateInfoEXT robust{VK_STRUCTURE_TYPE_PIPELINE_ROBUSTNESS_CREATE_INFO_EXT};
    CHECK(Complete().AddExtensionStruct(&robust).Hash() == Complete().Hash());
}

// =====================================================================================================================
// Steps 23 and 24: on the GPU
TRACE(step23_pipeline)
{
    auto gpu = MakeGpu(); const Device& device = gpu->device;                    //~
    Captured log;                                                                 //~
    std::span<const uint32_t> fullscreenVert(test21::k_fullscreen_vert);         //~
    std::span<const uint32_t> pushFrag(test21::k_push_frag);                      //~
    GraphicsPipelineBuilder b;
    b.AddShader(fullscreenVert, ShaderStage::Vertex).AddShader(pushFrag, ShaderStage::Fragment)
     .AddPushConstantRange(VK_SHADER_STAGE_FRAGMENT_BIT, 0u, 16u).AddColorAttachment(VK_FORMAT_R8G8B8A8_UNORM);
    Result<Pipeline> made = b.Build(device);              // Step 24
    VkPipeline handle = made->Handle();                   // not VK_NULL_HANDLE
    VkPipelineLayout layout = made->Layout();             // not VK_NULL_HANDLE: Build made it
    VkPipelineBindPoint point = made->BindPoint();        // VK_PIPELINE_BIND_POINT_GRAPHICS
    CHECK(made.HasValue() && handle != VK_NULL_HANDLE && layout != VK_NULL_HANDLE && point == VK_PIPELINE_BIND_POINT_GRAPHICS);
}

static VkPipelineLayout MakeLayout(const Device& device)
{
    VkPushConstantRange range{VK_SHADER_STAGE_FRAGMENT_BIT, 0u, 16u};
    VkPipelineLayoutCreateInfo li{};
    li.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO; li.pushConstantRangeCount = 1u; li.pPushConstantRanges = &range;
    VkPipelineLayout layout = VK_NULL_HANDLE;
    if (vkCreatePipelineLayout(device.Handle(), &li, nullptr, &layout) != VK_SUCCESS) std::exit(3);
    return layout;
}

TRACE(step24_build)
{
    auto gpu = MakeGpu(); const Device& device = gpu->device;                    //~
    Captured log;                                                                 //~
    std::span<const uint32_t> fullscreenVert(test21::k_fullscreen_vert);         //~
    std::span<const uint32_t> pushFrag(test21::k_push_frag);                      //~
    const uint64_t errors = ValidationErrorsOnThisThread();                       //~
    const int created = g_modulesCreated, destroyed = g_modulesDestroyed;         //~
    GraphicsPipelineBuilder b;
    b.AddShader(fullscreenVert, ShaderStage::Vertex).AddShader(pushFrag, ShaderStage::Fragment)
     .AddPushConstantRange(VK_SHADER_STAGE_FRAGMENT_BIT, 0u, 16u).AddColorAttachment(VK_FORMAT_R8G8B8A8_UNORM)
     .SetDebugName("sky");
    Result<Pipeline> sky = b.Build(device);
        // a pipeline, with a layout Build made
        // two modules made from the words, and destroyed again before Build returned
        // the log, at Info: "Pipeline built: 2 stages, 1 colour attachment (" then the time and " ms)"
    CHECK(sky.HasValue() && sky->Handle() != VK_NULL_HANDLE && sky->Layout() != VK_NULL_HANDLE);
    CHECK(g_modulesCreated == created + 2);
    CHECK(g_modulesDestroyed == destroyed + 2);
    WRONG("modules_kept", g_modulesDestroyed == destroyed);
    CHECK(log.sink->Records().size() == 1 && log.Starts(LogLevel::Info, "Pipeline built: 2 stages, 1 colour attachment (") &&
          log.sink->Records()[0].message.substr(log.sink->Records()[0].message.size() - 4) == " ms)");
    VkPipelineLayout mine = MakeLayout(device);                                   //~
    GraphicsPipelineBuilder withMine;
    withMine.AddShader(fullscreenVert, ShaderStage::Vertex).AddShader(pushFrag, ShaderStage::Fragment)
            .SetLayout(mine).AddColorAttachment(VK_FORMAT_R8G8B8A8_UNORM);
    {
        Result<Pipeline> p = withMine.Build(device);       // p->Layout() is mine
        CHECK(p.HasValue() && p->Layout() == mine);
    }                                                      // the pipeline is destroyed; mine is not
    vkDestroyPipelineLayout(device.Handle(), mine, nullptr);   // yours to destroy: the layer says nothing
    CHECK(ValidationErrorsOnThisThread() == errors);
}

// Step 24's By hand 1: modules kept alive for good are reported when the device goes
TRACE(byhand_step24_leak)
{
    uint64_t before = 0, atBuild = 0;
    Captured log;
    {
        auto gpu = MakeGpu();
        before = ValidationErrorsOnThisThread();
        auto p = GraphicsPipelineBuilder().AddShader(std::span<const uint32_t>(test21::k_fullscreen_vert), ShaderStage::Vertex)
                     .AddShader(std::span<const uint32_t>(test21::k_push_frag), ShaderStage::Fragment)
                     .AddPushConstantRange(VK_SHADER_STAGE_FRAGMENT_BIT, 0u, 16u).AddColorAttachment(VK_FORMAT_R8G8B8A8_UNORM).Build(gpu->device);
        CHECK(p.HasValue());
        atBuild = ValidationErrorsOnThisThread();
        CHECK(atBuild == before);
        WRONG("modules_kept", atBuild == before);
    }
    CHECK(ValidationErrorsOnThisThread() == before);
    WRONG("modules_kept", ValidationErrorsOnThisThread() > atBuild && log.Has("VUID-vkDestroyDevice-device-05137"));
}

// Step 24: the table, and By hand 3
TRACE(byhand_step24)
{
    auto gpu = MakeGpu(); const Device& device = gpu->device;
    Captured log;
    auto noVertex = GraphicsPipelineBuilder().AddShader(std::span<const uint32_t>(test21::k_push_frag), ShaderStage::Fragment)
                        .AddColorAttachment(VK_FORMAT_R8G8B8A8_UNORM).Build(device);
    CHECK(!noVertex && noVertex.GetError().Code() == ErrorCode::InvalidArgument);
    CHECK(noVertex.GetError().Detail() == "the pipeline description is not valid:\n  no vertex shader stage was set");
    CHECK(noVertex.GetError().Frames().size() == 1 && noVertex.GetError().Frames()[0].what == "Could not build the pipeline");
    CHECK(log.Count(LogLevel::Error) == 1);
    log.sink->Clear();
    WriteText("fs.vert", "#version 450\nvoid main() { vec2 p = vec2((gl_VertexIndex << 1) & 2, gl_VertexIndex & 2); gl_Position = vec4(p * 2.0 - 1.0, 0.0, 1.0); }\n");
    WriteText("broken.frag", kBrokenFrag);
    auto broken = GraphicsPipelineBuilder().AddShader("C:/frg-lesson21/fs.vert").AddShader("C:/frg-lesson21/broken.frag")
                      .AddColorAttachment(VK_FORMAT_R8G8B8A8_UNORM).Build(device);
    CHECK(!broken && broken.GetError().Code() == ErrorCode::ShaderCompileFailed);
    CHECK(broken.GetError().Frames().size() == 1 && broken.GetError().Frames()[0].what == "Could not build the pipeline");
    CHECK(log.Count(LogLevel::Error) == 1 && log.Starts(LogLevel::Error, "Fragment shader failed to compile: C:/frg-lesson21/broken.frag"));
    WRONG("stage_error_logged_again", log.Count(LogLevel::Error) == 2);
    log.sink->Clear();
    const uint32_t garbage[] = {0xDEADBEEFu, 0u, 0u, 0u, 0u, 0u};
    auto bad = GraphicsPipelineBuilder().AddShader(std::span<const uint32_t>(test21::k_fullscreen_vert), ShaderStage::Vertex)
                   .AddShader(garbage, ShaderStage::Fragment).AddColorAttachment(VK_FORMAT_R8G8B8A8_UNORM).Build(device);
    CHECK(!bad && bad.GetError().Code() == ErrorCode::InvalidSpirv && bad.GetError().Frames().size() == 1);
    CHECK(log.Count(LogLevel::Error) == 1 && log.sink->Records()[0].category == "Shader");
    std::filesystem::remove_all(kDir);
}

// =====================================================================================================================
// Step 25: the compute description
TRACE(step25_compute)
{
    VkPipelineRobustnessCreateInfoEXT robust{VK_STRUCTURE_TYPE_PIPELINE_ROBUSTNESS_CREATE_INFO_EXT};
    ComputePipelineBuilder b;
    b.SetShader("cull.comp").SetEntryPoint("cs").AddFlags(VK_PIPELINE_CREATE_DISPATCH_BASE_BIT).AddExtensionStruct(&robust);
        // shader: Compute, file "cull.comp", entry point "cs"
    CHECK(b.Desc().shader.stage == ShaderStage::Compute && b.Desc().shader.file == std::filesystem::path("cull.comp") && b.Desc().shader.entryPoint == "cs");
    VkComputePipelineCreateInfo info = MakeComputePipelineCreateInfo(b.Desc(), FakeModule(5), FakeLayout(9));
        // info: pNext &robust; flags DISPATCH_BASE; layout 9; basePipelineIndex -1
        // info.stage: its sType; COMPUTE_BIT, module 5, pName "cs"
    CHECK(info.sType == VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO && info.pNext == &robust && info.flags == VK_PIPELINE_CREATE_DISPATCH_BASE_BIT);
    CHECK(info.layout == FakeLayout(9) && info.basePipelineIndex == -1);
    CHECK(info.stage.sType == VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO && info.stage.stage == VK_SHADER_STAGE_COMPUTE_BIT);
    CHECK(info.stage.module == FakeModule(5) && std::string(info.stage.pName) == "cs" && info.stage.pName == b.Desc().shader.entryPoint.c_str());
    b.AddPushConstantRange(VK_SHADER_STAGE_COMPUTE_BIT, 0u, 16u);   // one range: compute, 16 bytes at offset 0
    CHECK(b.Desc().pushConstants.size() == 1 && b.Desc().pushConstants[0].size == 16u && b.Desc().pushConstants[0].offset == 0u &&
          b.Desc().pushConstants[0].stageFlags == VK_SHADER_STAGE_COMPUTE_BIT);
    b.SetShader("other.comp");                     // a new shader: file "other.comp", entry point "main" again
    CHECK(b.Desc().shader.file == std::filesystem::path("other.comp") && b.Desc().shader.entryPoint == "main");
}

// =====================================================================================================================
// Step 26: a buffer binds itself
TRACE(step26_bind)
{
    auto gpu = MakeGpu(); const Device& device = gpu->device;                    //~
    Captured log;                                                                 //~
    MemoryAllocator allocator = MemoryAllocator::Create(device).Value();          //~
    CommandPoolDesc pd;                                                           //~
    pd.queueFamily = device.GraphicsQueue().FamilyIndex();                        //~
    CommandPool pool = CommandPool::Create(device, pd).Value();                   //~
    const uint64_t errors = ValidationErrorsOnThisThread();                       //~
    const int vertexBinds = g_vertexBinds, indexBinds = g_indexBinds;             //~
    Buffer vertices = BufferBuilder().SetSize(36u).AddUsage(VK_BUFFER_USAGE_VERTEX_BUFFER_BIT)
                          .SetMemory(MemoryUsage::HostVisible).Build(device, allocator).Value();
    Buffer storage = BufferBuilder().SetSize(64u).AddUsage(VK_BUFFER_USAGE_STORAGE_BUFFER_BIT)
                         .SetMemory(MemoryUsage::HostVisible).Build(device, allocator).Value();
    int assertions = 0;
    std::string condition;
    SetAssertHandler([&](const AssertionInfo& info) { ++assertions; condition = info.condition; });
    Result<void> ran = ImmediateSubmit(device, pool, [&](VkCommandBuffer cb) {
        vertices.BindAsVertexBuffer(cb);                       // recorded: vertices at binding 0, offset 0
        CHECK(g_vertexBinds == vertexBinds + 1 && assertions == 0 && g_lastFirstBinding == 0u && g_lastVertexOffset == 0u);
        storage.BindAsVertexBuffer(cb);                        // assertions 1, "vertex buffer usage"; nothing recorded
        CHECK(assertions == 1 && condition == "vertex buffer usage" && g_vertexBinds == vertexBinds + 1);
        WRONG("recorded_after_assert", g_vertexBinds == vertexBinds + 2);
        storage.BindAsIndexBuffer(cb, VK_INDEX_TYPE_UINT32);   // assertions 2, "index buffer usage"; nothing recorded
        CHECK(assertions == 2 && condition == "index buffer usage" && g_indexBinds == indexBinds);
    });                                                        // ran, and the validation layer said nothing
    CHECK(ran.HasValue() && ValidationErrorsOnThisThread() == errors);
    WRONG("recorded_after_assert", ValidationErrorsOnThisThread() > errors && log.Has("VUID-vkCmdBindVertexBuffers-pBuffers-00627"));
    SetAssertHandler(nullptr);
}
