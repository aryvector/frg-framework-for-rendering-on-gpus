// Lesson 47's traces, each with a check for every state its comments claim (maintainer/tools/traces.py 47 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. Wrong versions: renders/variants.py, each one
// change to the lesson's answer (answer/src/Pipelines/Pipeline.cpp or GraphicsPipelineBuilder.cpp), which is linked
// first, so the answer's definitions are what runs. The byhand_ traces check the By-hand answers and the further cases.
// The GPU traces (Steps 10 to 13) run on this machine's lavapipe (llvmpipe, Vulkan 1.4.318) with validation layer
// 1.4.357, through the framework's own Instance and Device, made as the tests' MakeGpu makes them, and under a
// messenger that answers VK_TRUE, as the tests' StopReportedCalls does: a reported call stops in the layer.
// Files are written in the folder the program runs in, and removed at the end of each trace.
#include <Core/Log.hpp>
#include <Core/Result.hpp>
#include <Devices/Device.hpp>
#include <Devices/Instance.hpp>
#include <Pipelines/GraphicsPipelineBuilder.hpp>
#include <Pipelines/Pipeline.hpp>
#include <Shaders/ShaderModule.hpp>
#include <vulkan/vulkan.h>
#include "trace_support.hpp"

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <utility>
#include <vector>

using namespace FRG::Core;
using namespace FRG::Devices;
using namespace FRG::Pipelines;

// =====================================================================================================================
// Step 9: InspectCache on the 32 bytes the course's GPU saved (renders/make.out, the blob read as the header)
static const uint8_t kSaved[32] = {0x20, 0, 0, 0, 0x01, 0, 0, 0, 0x05, 0, 0x01, 0, 0, 0, 0, 0,
                                   't', '-', '7', '6', '6', '9', '0', '9', 'b', '3', '2', '1', ')', 'a', 'a', 'a'};

TRACE(step9)
{
    const uint8_t saved[32] = {0x20, 0, 0, 0,  0x01, 0, 0, 0,  0x05, 0, 0x01, 0,  0, 0, 0, 0,     // Step 3's header
                               't', '-', '7', '6', '6', '9', '0', '9', 'b', '3', '2', '1', ')', 'a', 'a', 'a'};
    CHECK(std::memcmp(saved, kSaved, 32u) == 0);
    std::span<const std::byte> blob = std::as_bytes(std::span(saved));   // the same 32 bytes, as std::byte
    CHECK(blob.size() == 32u && std::memcmp(blob.data(), saved, 32u) == 0);
    CacheHeader here;                          // the header this GPU writes: every field 0 so far
    CHECK(here.headerSize == 0u && here.headerVersion == 0u && here.vendorId == 0u && here.deviceId == 0u && std::all_of(std::begin(here.uuid), std::end(here.uuid), [](uint8_t c) { return c == 0u; }));
    here.headerSize = 32u;
    here.headerVersion = 1u;
    here.vendorId = 0x10005u;
    here.deviceId = 0x0u;
    std::memcpy(here.uuid, "t-766909b321)aaa", 16u);
    CacheVerdict v1 = InspectCache(blob, here);              // Usable
    CHECK(v1 == CacheVerdict::Usable);
    WRONG("exactly32_toosmall", v1 == CacheVerdict::TooSmall);
    WRONG("vendor_device_swapped", v1 == CacheVerdict::WrongVendor);
    CacheVerdict v2 = InspectCache(blob.first(31u), here);   // TooSmall: 31 bytes cannot hold the header
    CHECK(v2 == CacheVerdict::TooSmall);
    here.uuid[15] = 'b';                                     // a driver whose UUID ends in b
    CacheVerdict v3 = InspectCache(blob, here);              // WrongUuid
    CHECK(v3 == CacheVerdict::WrongUuid);
    WRONG("uuid8", v3 == CacheVerdict::Usable);
    WRONG("cast_reads", v1 == CacheVerdict::Usable && v2 == CacheVerdict::TooSmall && v3 == CacheVerdict::WrongUuid);
}

// The further cases: the tests' own, on Step 3's bytes. A copy of the blob with one byte changed is "the blob from".
static CacheHeader Here()
{
    CacheHeader h;
    h.headerSize = 32u; h.headerVersion = 1u; h.vendorId = 0x10005u; h.deviceId = 0x0u;
    std::memcpy(h.uuid, "t-766909b321)aaa", 16u);
    return h;
}
static std::vector<std::byte> SavedCopy()
{
    std::vector<std::byte> b(32u);
    std::memcpy(b.data(), kSaved, 32u);
    return b;
}
TRACE(byhand_step9)
{
    const CacheHeader here = Here();
    auto b = SavedCopy();
    CHECK(InspectCache({}, here) == CacheVerdict::TooSmall);                                       // 0 bytes
    CHECK(InspectCache(std::span<const std::byte>(b.data(), 8u), here) == CacheVerdict::TooSmall);   // 8 bytes
    auto longer = SavedCopy(); longer.resize(64u);                                                 // header, then 32 more
    CHECK(InspectCache(longer, here) == CacheVerdict::Usable);
    b[10] = std::byte{0x02};                                       // vendor 0x20005: another vendor
    CHECK(InspectCache(b, here) == CacheVerdict::WrongVendor);
    b[12] = std::byte{0x01};                                       // and device 1: another model too
    CHECK(InspectCache(b, here) == CacheVerdict::WrongVendor);
    WRONG("device_first", InspectCache(b, here) == CacheVerdict::WrongDevice);
    b = SavedCopy(); b[12] = std::byte{0x01};                      // device 1 alone
    CHECK(InspectCache(b, here) == CacheVerdict::WrongDevice);
    for (size_t i : {16u, 23u, 31u}) {                             // UUID bytes 0, 7 and 15
        b = SavedCopy(); b[i] = std::byte(uint8_t(b[i]) ^ 0xFFu);
        CHECK(InspectCache(b, here) == CacheVerdict::WrongUuid);
    }
    b = SavedCopy(); b[31] = std::byte{'b'};
    WRONG("uuid8", InspectCache(b, here) == CacheVerdict::Usable);
    b = SavedCopy();                                               // size 16, version 99, vendor and UUID wrong
    b[0] = std::byte{16}; b[4] = std::byte{99}; b[10] = std::byte{0x02}; b[16] = std::byte{'x'};
    CHECK(InspectCache(b, here) == CacheVerdict::BadHeaderSize);
    b[0] = std::byte{32};                                          // the size put right
    CHECK(InspectCache(b, here) == CacheVerdict::BadVersion);
    // Step 4's file of x's: the size field reads 0x78787878, not 32
    const std::vector<std::byte> xs(100u, std::byte{'x'});
    CHECK(InspectCache(xs, here) == CacheVerdict::BadHeaderSize);
    // The vendor and the device read from each other's place: this GPU's own blob is refused
    WRONG("vendor_device_swapped", InspectCache(SavedCopy(), here) == CacheVerdict::WrongVendor);
    // A cast that reads each field in place (Step 9, "Also required"): the same verdicts on x64, even with the blob at
    // an odd address, where no uint32_t would be placed
    WRONG("cast_reads", InspectCache(xs, here) == CacheVerdict::BadHeaderSize);
    std::vector<std::byte> odd(33u);
    std::memcpy(odd.data() + 1, kSaved, 32u);
    const std::span<const std::byte> at1(odd.data() + 1, 32u);    // the blob, from byte 1 of odd
    CHECK(reinterpret_cast<uintptr_t>(at1.data()) % 4u != 0u && InspectCache(at1, here) == CacheVerdict::Usable);
    WRONG("cast_reads", reinterpret_cast<uintptr_t>(at1.data()) % 4u != 0u && InspectCache(at1, here) == CacheVerdict::Usable);
    odd[1 + 4] = std::byte{2};                                     // version 2
    WRONG("cast_reads", InspectCache(at1, here) == CacheVerdict::BadVersion);
    odd[1 + 4] = std::byte{1}; odd[1 + 10] = std::byte{0x02};      // vendor 0x20005
    WRONG("cast_reads", InspectCache(at1, here) == CacheVerdict::WrongVendor);
    odd[1 + 10] = std::byte{0x01}; odd[1 + 12] = std::byte{0x01};  // device 1
    WRONG("cast_reads", InspectCache(at1, here) == CacheVerdict::WrongDevice);
}

// =====================================================================================================================
// The GPU: an instance and a device as the tests make them, a messenger that answers VK_TRUE, and FRG's log kept.
static std::vector<std::string> g_reports;
static VKAPI_ATTR VkBool32 VKAPI_CALL Keep(VkDebugUtilsMessageSeverityFlagBitsEXT severity, VkDebugUtilsMessageTypeFlagsEXT,
                                           const VkDebugUtilsMessengerCallbackDataEXT* data, void*)
{
    if (!(severity & VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT)) return VK_FALSE;
    g_reports.push_back(data->pMessageIdName ? data->pMessageIdName : "");
    if (*::trace::Variant()) std::printf("  report: %s\n", g_reports.back().c_str());
    return VK_TRUE;
}
static bool Reported(const char* id)
{
    return std::any_of(g_reports.begin(), g_reports.end(), [&](const std::string& r) { return r.find(id) != std::string::npos; });
}
struct Kit
{
    Instance instance;
    std::optional<Device> device;
    VkDebugUtilsMessengerEXT keep{VK_NULL_HANDLE};
    ~Kit()
    {
        device.reset();         // the device first, while the messenger still hears what its destruction reports
        const auto destroy = reinterpret_cast<PFN_vkDestroyDebugUtilsMessengerEXT>(
            vkGetInstanceProcAddr(instance.Handle(), "vkDestroyDebugUtilsMessengerEXT"));
        if (keep && destroy) destroy(instance.Handle(), keep, nullptr);
    }
};
static std::unique_ptr<Kit> MakeKit()
{
    auto instance = InstanceBuilder().SetApplicationName("lesson 47 traces").SetValidation(true).Build();
    if (!instance) { std::printf("no instance: %s\n", instance.GetError().Detail().c_str()); std::exit(2); }
    DeviceBuilder builder;
    builder.SetPresentRequired(false);
    auto device = builder.Build(*instance);
    if (!device) { std::printf("no device: %s\n", device.GetError().Detail().c_str()); std::exit(2); }
    std::unique_ptr<Kit> kit(new Kit{std::move(instance).Value(), std::move(device).Value()});
    VkDebugUtilsMessengerCreateInfoEXT mi{};
    mi.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT;
    mi.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
    mi.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT;
    mi.pfnUserCallback = Keep;
    const auto create = reinterpret_cast<PFN_vkCreateDebugUtilsMessengerEXT>(
        vkGetInstanceProcAddr(kit->instance.Handle(), "vkCreateDebugUtilsMessengerEXT"));
    if (create) create(kit->instance.Handle(), &mi, nullptr, &kit->keep);
    g_reports.clear();
    return kit;
}
static std::shared_ptr<MemorySink> g_sink;
static void Listen() { Log::ClearSinks(); g_sink = std::make_shared<MemorySink>(); Log::AddSink(g_sink); }
static std::vector<LogRecord> Records(LogLevel level, const char* category = "Pipeline")
{
    std::vector<LogRecord> out;
    for (const auto& r : g_sink->Records()) if (r.level == level && r.category == category) out.push_back(r);
    return out;
}
static bool Logged(LogLevel level, const std::string& exactly)
{
    for (const auto& r : Records(level)) if (r.message == exactly) return true;
    return false;
}
static std::string Full(const char* name) { return std::filesystem::absolute(name).generic_string(); }
static std::vector<std::byte> ReadAll(const std::filesystem::path& p)
{
    std::ifstream f(p, std::ios::binary);
    std::vector<char> raw((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
    std::vector<std::byte> out(raw.size());
    std::memcpy(out.data(), raw.data(), raw.size());
    return out;
}
static void Write(const std::filesystem::path& f, const std::vector<std::byte>& b)
{
    std::ofstream(f, std::ios::binary).write(reinterpret_cast<const char*>(b.data()), std::streamsize(b.size()));
}

// =====================================================================================================================
// Step 10: the create info, Create, Handle and the deleter
TRACE(step10)
{
    const std::byte blob[48]{};
    VkPipelineCacheCreateInfo info = MakePipelineCacheCreateInfo(blob, VK_PIPELINE_CACHE_CREATE_EXTERNALLY_SYNCHRONIZED_BIT);
                                     // sType PIPELINE_CACHE_CREATE_INFO, flags EXTERNALLY_SYNCHRONIZED,
                                     // initialDataSize 48, pInitialData blob itself: nothing is copied
    CHECK(info.sType == VK_STRUCTURE_TYPE_PIPELINE_CACHE_CREATE_INFO && info.pNext == nullptr);
    CHECK(info.flags == VK_PIPELINE_CACHE_CREATE_EXTERNALLY_SYNCHRONIZED_BIT);
    CHECK(info.initialDataSize == 48u && info.pInitialData == blob);
    WRONG("flags_dropped", info.flags == 0u);
    VkPipelineCacheCreateInfo empty = MakePipelineCacheCreateInfo({});   // initialDataSize 0, pInitialData null, flags 0
    CHECK(empty.initialDataSize == 0u && empty.pInitialData == nullptr && empty.flags == 0u);
    {
        auto kit = MakeKit();                                    //~
        const Device& device = *kit->device;                     //~
        Listen();                                                //~
        auto cache = PipelineCache::Create(device);              // a cache: cache->Handle() is not VK_NULL_HANDLE
        CHECK(cache && cache->Handle() != VK_NULL_HANDLE);
        if (!cache) return;                                      //~
        size_t bytes = 0;
        VkResult r = vkGetPipelineCacheData(device.Handle(), cache->Handle(), &bytes, nullptr);  // VK_SUCCESS, bytes 32
        CHECK(r == VK_SUCCESS && bytes == 32u);
        PipelineCache moved = std::move(cache).Value();          // moved holds the handle
        CHECK(moved.Handle() != VK_NULL_HANDLE);
        CHECK(Records(LogLevel::Error).empty() && g_reports.empty());
    }   // moved, then the device, destroyed: the layer reports nothing
    CHECK(g_reports.empty());
    WRONG("deleter_nothing", Reported("VUID-vkDestroyDevice-device-05137"));
    Log::ClearSinks();                                           //~
}

// The further case: EXTERNALLY_SYNCHRONIZED on this device, whose pipelineCreationCacheControl is off, in the tests
TRACE(byhand_step10)
{
    auto kit = MakeKit();
    const Device& device = *kit->device;
    Listen();
    const uint64_t before = ValidationErrorsOnThisThread();
    auto synced = PipelineCache::Create(device, VK_PIPELINE_CACHE_CREATE_EXTERNALLY_SYNCHRONIZED_BIT);
    const uint64_t added = ValidationErrorsOnThisThread() - before;
    CHECK(!synced);
    CHECK(!synced && synced.GetError().Code() == ErrorCode::VulkanCallFailed
          && synced.GetError().Vk() == VK_ERROR_VALIDATION_FAILED_EXT
          && synced.GetError().Detail().find("vkCreatePipelineCache") != std::string::npos);
    CHECK(added == 1u && Reported("VUID-VkPipelineCacheCreateInfo-pipelineCreationCacheControl-02892"));
    CHECK(Records(LogLevel::Error).size() == 1u);                // logged once, in the Pipeline category
    WRONG("flags_dropped", synced && added == 0u);
    WRONG("create_not_logged", !synced && Records(LogLevel::Error).empty());
    Log::ClearSinks();
}

// =====================================================================================================================
// Step 11: SaveToFile
TRACE(step11)
{
    auto kit = MakeKit();                                        //~
    const Device& device = *kit->device;                         //~
    Listen();                                                    //~
    std::filesystem::remove_all("no_such_folder");               //~
    auto cache = PipelineCache::Create(device);
    auto saved = cache->SaveToFile("saved.cache");
                // success. Info "Pipeline cache saved: <this folder>/saved.cache (32 bytes)"
                // saved.cache holds the 32 bytes, Step 3's header
    CHECK(saved);
    CHECK(Logged(LogLevel::Info, "Pipeline cache saved: " + Full("saved.cache") + " (32 bytes)"));
    CHECK(std::filesystem::file_size("saved.cache") == 32u && ReadAll("saved.cache").size() == 32u
          && std::memcmp(ReadAll("saved.cache").data(), kSaved, 32u) == 0);
    WRONG("save_path_as_given", Logged(LogLevel::Info, "Pipeline cache saved: saved.cache (32 bytes)"));
    g_sink->Clear();                                             //~
    auto failed = cache->SaveToFile("no_such_folder/x.cache");
                // FileNotFound: "could not write the pipeline cache to <this folder>/no_such_folder/x.cache"
                // and one Error record, in the Pipeline category
    CHECK(!failed && failed.GetError().Code() == ErrorCode::FileNotFound
          && failed.GetError().Detail() == "could not write the pipeline cache to " + Full("no_such_folder/x.cache"));
    CHECK(Records(LogLevel::Error).size() == 1u && Records(LogLevel::Info).empty());
    WRONG("write_not_checked", failed && Logged(LogLevel::Info, "Pipeline cache saved: " + Full("no_such_folder/x.cache") + " (32 bytes)"));
    WRONG("save_logged_twice", Records(LogLevel::Error).size() == 2u);
    std::filesystem::remove("saved.cache");                      //~
    Log::ClearSinks();                                           //~
}

// Step 11, By hand: what a text stream does to the byte 10 on Windows (the C runtime's text mode), measured
TRACE(byhand_step11)
{
    { std::ofstream text("t.bin"); text << '\n'; }
    { std::ofstream binary("b.bin", std::ios::binary); binary << '\n'; }
    CHECK(std::filesystem::file_size("t.bin") == 2u);                       // 13 10
    CHECK(std::filesystem::file_size("b.bin") == 1u);                       // 10
    const auto t = ReadAll("t.bin");
    CHECK(t.size() == 2u && t[0] == std::byte{13} && t[1] == std::byte{10});
    std::ifstream back("t.bin");                                            // read back as text: one character, 10
    std::vector<char> chars((std::istreambuf_iterator<char>(back)), std::istreambuf_iterator<char>());
    CHECK(chars.size() == 1u && chars[0] == '\n');
    back.close();
    // Step 3's 32 bytes hold neither 10 nor 13 nor 26 (Ctrl-Z, the text-mode end of file): a text stream writes them unchanged
    CHECK(std::none_of(std::begin(kSaved), std::end(kSaved), [](uint8_t c) { return c == 10 || c == 13 || c == 26; }));
    std::filesystem::remove("t.bin");
    std::filesystem::remove("b.bin");
}

// =====================================================================================================================
// Step 12: FromFile
TRACE(step12)
{
    auto kit = MakeKit();                                                   //~
    const Device& device = *kit->device;                                    //~
    Listen();                                                               //~
    std::filesystem::remove("none.cache");                                  //~
    auto first = PipelineCache::Create(device);                             //~
    if (!first || !first->SaveToFile("saved.cache")) { CHECK(false); return; }   //~
    auto driver = ReadAll("saved.cache"); driver[31] = std::byte{'b'}; Write("driver.cache", driver);   //~
    Write("junk.cache", std::vector<std::byte>(100u, std::byte{'x'}));      //~
    g_sink->Clear();                                                        //~
    auto loaded = PipelineCache::FromFile(device, "saved.cache");
                 // a cache. Info "Pipeline cache loaded: <this folder>/saved.cache (32 bytes)"
    CHECK(loaded && loaded->Handle() != VK_NULL_HANDLE);
    CHECK(Logged(LogLevel::Info, "Pipeline cache loaded: " + Full("saved.cache") + " (32 bytes)"));
    CHECK(Records(LogLevel::Warning).empty());
    WRONG("headerof_no_vendor", Logged(LogLevel::Warning, "Pipeline cache " + Full("saved.cache") + " was saved on another GPU: starting empty"));
    auto missing = PipelineCache::FromFile(device, "none.cache");
                 // a cache. Warning "Pipeline cache <this folder>/none.cache does not exist yet: starting empty"
    CHECK(missing && missing->Handle() != VK_NULL_HANDLE);
    CHECK(Logged(LogLevel::Warning, "Pipeline cache " + Full("none.cache") + " does not exist yet: starting empty"));
    WRONG("missing_is_error", !missing);
    auto foreign = PipelineCache::FromFile(device, "driver.cache");
                 // a cache. Warning "Pipeline cache <this folder>/driver.cache was saved by another driver version: starting empty"
    CHECK(foreign && foreign->Handle() != VK_NULL_HANDLE);
    CHECK(Logged(LogLevel::Warning, "Pipeline cache " + Full("driver.cache") + " was saved by another driver version: starting empty"));
    auto junk = PipelineCache::FromFile(device, "junk.cache");
                 // a cache. Warning "Pipeline cache <this folder>/junk.cache is not a pipeline cache this driver can read: starting empty"
    CHECK(junk && junk->Handle() != VK_NULL_HANDLE);
    CHECK(Logged(LogLevel::Warning, "Pipeline cache " + Full("junk.cache") + " is not a pipeline cache this driver can read: starting empty"));
    CHECK(Records(LogLevel::Warning).size() == 3u && Records(LogLevel::Error).empty() && g_reports.empty());
    WRONG("no_inspect", Logged(LogLevel::Info, "Pipeline cache loaded: " + Full("junk.cache") + " (100 bytes)"));
    WRONG("one_message", Logged(LogLevel::Warning, "Pipeline cache " + Full("driver.cache") + " is not a pipeline cache this driver can read: starting empty"));
    for (const char* f : {"saved.cache", "driver.cache", "junk.cache"}) std::filesystem::remove(f);   //~
    Log::ClearSinks();                                                      //~
}

// The further cases of Step 12: a vendor, a device, a file cut short; HeaderOf's 32 and version 1
TRACE(byhand_step12)
{
    auto kit = MakeKit();
    const Device& device = *kit->device;
    Listen();
    auto first = PipelineCache::Create(device);
    if (!first || !first->SaveToFile("saved.cache")) { CHECK(false); return; }
    auto blob = ReadAll("saved.cache");
    CHECK(blob.size() == 32u && std::memcmp(blob.data(), kSaved, 32u) == 0);   // this run's file is Step 3's 32 bytes
    auto gpu = blob; gpu[8] = std::byte(uint8_t(gpu[8]) ^ 1u); Write("gpu.cache", gpu);         // vendor 0x10004
    auto model = blob; model[12] = std::byte(uint8_t(model[12]) ^ 1u); Write("model.cache", model);   // device 1
    Write("short.cache", std::vector<std::byte>(blob.begin(), blob.begin() + 16));
    g_sink->Clear();
    auto a = PipelineCache::FromFile(device, "gpu.cache");
    auto b = PipelineCache::FromFile(device, "model.cache");
    auto c = PipelineCache::FromFile(device, "short.cache");
    CHECK(a && b && c);
    CHECK(Logged(LogLevel::Warning, "Pipeline cache " + Full("gpu.cache") + " was saved on another GPU: starting empty"));
    CHECK(Logged(LogLevel::Warning, "Pipeline cache " + Full("model.cache") + " was saved on another GPU: starting empty"));
    CHECK(Logged(LogLevel::Warning, "Pipeline cache " + Full("short.cache") + " is not a pipeline cache this driver can read: starting empty"));
    for (const char* f : {"saved.cache", "gpu.cache", "model.cache", "short.cache"}) std::filesystem::remove(f);
    Log::ClearSinks();
}

// =====================================================================================================================
// Step 13: the builder's cache
TRACE(step13)
{
    auto kit = MakeKit();                                        //~
    const Device& device = *kit->device;                         //~
    auto cache = PipelineCache::Create(device);                  //~
    if (!cache) { CHECK(false); return; }                        //~
    GraphicsPipelineBuilder b;                       // b.Desc().cache: VK_NULL_HANDLE, no cache
    CHECK(b.Desc().cache == VK_NULL_HANDLE);
    b.SetCache(*cache);                              // b.Desc().cache: cache->Handle()
    CHECK(b.Desc().cache == cache->Handle());
    WRONG("setcache_raw_ignored", b.Desc().cache == VK_NULL_HANDLE);
    auto raw = reinterpret_cast<VkPipelineCache>(uintptr_t(0x47));
    GraphicsPipelineBuilder c;
    c.SetCache(raw).SetCullMode(CullMode::None);     // c.Desc().cache: 0x47, and the calls chain
    CHECK(c.Desc().cache == raw && c.Desc().rasterization.cullMode == VK_CULL_MODE_NONE);
}

// Step 13, the whole path: a pipeline built through a cache, saved, loaded, and built through again
static const char* kVert = "#version 450\nvoid main() { gl_Position = vec4(float(gl_VertexIndex & 1), float(gl_VertexIndex >> 1), 0.0, 1.0); }\n";
static const char* kFrag = "#version 450\nlayout(location = 0) out vec4 o;\nvoid main() { o = vec4(1.0); }\n";
TRACE(byhand_step13)
{
    auto kit = MakeKit();
    const Device& device = *kit->device;
    Listen();
    auto vert = FRG::Shaders::CompileGlsl(kVert, FRG::Shaders::ShaderStage::Vertex, "t.vert");
    auto frag = FRG::Shaders::CompileGlsl(kFrag, FRG::Shaders::ShaderStage::Fragment, "t.frag");
    if (!vert || !frag) { std::printf("no SPIR-V\n"); CHECK(false); return; }
    auto build = [&](const PipelineCache& cache) {
        return GraphicsPipelineBuilder()
            .AddShader(std::span<const uint32_t>(vert->spirv), FRG::Shaders::ShaderStage::Vertex)
            .AddShader(std::span<const uint32_t>(frag->spirv), FRG::Shaders::ShaderStage::Fragment)
            .AddColorAttachment(VK_FORMAT_R8G8B8A8_UNORM).SetCache(cache).Build(device);
    };
    auto cache = PipelineCache::Create(device);
    if (!cache) { CHECK(false); return; }
    auto built = build(*cache);
    CHECK(built);
    auto saved = cache->SaveToFile("e2e.cache");
    CHECK(saved);
    auto loaded = PipelineCache::FromFile(device, "e2e.cache");
    if (!loaded) { CHECK(false); return; }
    auto again = build(*loaded);
    CHECK(again);
    CHECK(Records(LogLevel::Warning).empty() && g_reports.empty());
    std::filesystem::remove("e2e.cache");
    Log::ClearSinks();
}
