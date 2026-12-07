// Lesson 47's measurements on the course's GPU, built against the reference engine (make.py): a pipeline cache's blob
// and its header; twenty pipelines built with no cache, into an empty cache, through the same cache again, and through
// a cache loaded from the saved blob, timed; what InspectCache says of altered blobs; and what Vulkan does with a blob
// from another driver. It needs the reference engine, which is not in your copy; its output is make.out.
#include "TestSupport.hpp"
#include "GpuDevice.hpp"
#include "Test21Spirv.hpp"
#include <Pipelines/GraphicsPipelineBuilder.hpp>
#include <Core/Log.hpp>
#include <Pipelines/Pipeline.hpp>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>
using namespace FRG::Core;
using namespace FRG::Devices;
using namespace FRG::Shaders;
using namespace FRG::Pipelines;

namespace {
std::shared_ptr<MemorySink> gSink;
std::string Messages()
{
    std::string out;
    // The layer's records only (category Validation), each named by the VUID in its text: layer 1.4.357 no longer
    // starts a message with "[ VUID ]", it ends it with the specification's link, which holds the VUID.
    for (const auto& r : gSink->Records()) {
        if (r.category != "Validation") continue;
        const auto at = r.message.rfind("VUID-");
        const auto end = at == std::string::npos ? at : r.message.find_first_not_of(
            "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_", at);
        out += (out.empty() ? "" : ", ") + (at == std::string::npos ? r.message.substr(0, 80) : r.message.substr(at, end - at));
    }
    gSink->Clear();
    return out.empty() ? "nothing" : out;
}
// Twenty different pipelines: four blend modes times five depth tests, all from the same two shaders.
GraphicsPipelineBuilder Variant(int k)
{
    static const BlendMode blends[] = {BlendMode::Opaque, BlendMode::AlphaBlend, BlendMode::Additive, BlendMode::PremultipliedAlpha};
    static const VkCompareOp ops[] = {VK_COMPARE_OP_LESS, VK_COMPARE_OP_LESS_OR_EQUAL, VK_COMPARE_OP_GREATER, VK_COMPARE_OP_EQUAL, VK_COMPARE_OP_ALWAYS};
    GraphicsPipelineBuilder b;
    b.AddShader(std::span<const uint32_t>(test21::k_fullscreen_vert), ShaderStage::Vertex)
     .AddShader(std::span<const uint32_t>(test21::k_push_frag), ShaderStage::Fragment)
     .AddPushConstantRange(VK_SHADER_STAGE_FRAGMENT_BIT, 0u, 16u).SetCullMode(CullMode::None)
     .AddColorAttachment(VK_FORMAT_R8G8B8A8_UNORM, blends[k % 4]).SetDepthFormat(VK_FORMAT_D32_SFLOAT).SetDepthTest(true, ops[k / 4]);
    return b;
}
// Builds the twenty (through `cache` unless it is null), returns the milliseconds.
double BuildAll(const Device& d, VkPipelineCache cache)
{
    const auto start = std::chrono::steady_clock::now();
    for (int k = 0; k < 20; ++k) {
        auto b = Variant(k);
        if (cache) b.SetCache(cache);
        auto p = b.Build(d);
        REQUIRE(p);
    }
    return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
}
std::vector<std::byte> Blob(VkDevice d, VkPipelineCache c)
{
    size_t n = 0;
    vkGetPipelineCacheData(d, c, &n, nullptr);
    std::vector<std::byte> b(n);
    vkGetPipelineCacheData(d, c, &n, b.data());
    return b;
}
VkPipelineCache Make(VkDevice d, const std::vector<std::byte>& initial, VkResult* result = nullptr)
{
    VkPipelineCacheCreateInfo ci{};
    ci.sType = VK_STRUCTURE_TYPE_PIPELINE_CACHE_CREATE_INFO;
    ci.initialDataSize = initial.size();
    ci.pInitialData = initial.empty() ? nullptr : initial.data();
    VkPipelineCache c = VK_NULL_HANDLE;
    const VkResult r = vkCreatePipelineCache(d, &ci, nullptr, &c);
    if (result) *result = r;
    return c;
}
const char* VerdictName(CacheVerdict v)
{
    switch (v) {
    case CacheVerdict::Usable: return "Usable"; case CacheVerdict::TooSmall: return "TooSmall";
    case CacheVerdict::BadHeaderSize: return "BadHeaderSize"; case CacheVerdict::BadVersion: return "BadVersion";
    case CacheVerdict::WrongVendor: return "WrongVendor"; case CacheVerdict::WrongDevice: return "WrongDevice";
    case CacheVerdict::WrongUuid: return "WrongUuid";
    }
    return "?";
}
} // namespace

TEST_CASE("Lesson 47 measurements")
{
    FRG_REQUIRE_GPU();
    gSink = std::make_shared<MemorySink>();
    Log::AddSink(gSink);
    auto gpu = FRG::Test::MakeGpu();
    const VkDevice d = gpu.device.Handle();
    const VkPhysicalDeviceProperties& p = gpu.device.Properties();
    std::printf("== the course's GPU: %s, vendor 0x%x, device 0x%x\n  driver version %u (%u.%u.%u, unpacked as Vulkan packs a version)\n",
                p.deviceName, p.vendorID, p.deviceID, p.driverVersion, VK_API_VERSION_MAJOR(p.driverVersion),
                VK_API_VERSION_MINOR(p.driverVersion), VK_API_VERSION_PATCH(p.driverVersion));
    std::string uuid;
    for (uint8_t b : p.pipelineCacheUUID) { char t[4]; std::snprintf(t, sizeof t, "%02x", b); uuid += t; }
    std::string ascii;
    for (uint8_t b : p.pipelineCacheUUID) ascii += (b >= 32 && b < 127) ? char(b) : '.';
    std::printf("  pipelineCacheUUID %s\n    read as ASCII text: \"%s\"\n", uuid.c_str(), ascii.c_str());
    VkPhysicalDeviceDriverProperties driverProps{};
    driverProps.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DRIVER_PROPERTIES;
    VkPhysicalDeviceProperties2 p2{};
    p2.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2;
    p2.pNext = &driverProps;
    vkGetPhysicalDeviceProperties2(gpu.device.PhysicalHandle(), &p2);
    std::printf("  driverInfo \"%s\"\n", driverProps.driverInfo);

    std::printf("== twenty pipelines, milliseconds to build them all, three rounds\n");
    std::printf("  round  no cache  empty cache  same cache again  loaded from its blob\n");
    std::vector<std::byte> blob;
    std::string sizes;                 // the blob's size after each pass of twenty into the cache, both passes, each round
    for (int round = 0; round < 3; ++round) {
        const double none = BuildAll(gpu.device, VK_NULL_HANDLE);
        VkPipelineCache cache = Make(d, {});
        const double empty = BuildAll(gpu.device, cache);
        const size_t afterFirst = Blob(d, cache).size();
        const double again = BuildAll(gpu.device, cache);
        const auto saved = Blob(d, cache);
        VkPipelineCache loaded = Make(d, saved);
        const double fromBlob = BuildAll(gpu.device, loaded);
        std::printf("  round %d %8.1f %12.1f %17.1f %21.1f\n", round + 1, none, empty, again, fromBlob);
        sizes += " " + std::to_string(afterFirst) + " " + std::to_string(saved.size());
        if (round == 0) blob = saved;
        vkDestroyPipelineCache(d, cache, nullptr);
        vkDestroyPipelineCache(d, loaded, nullptr);
    }
    std::printf("  the cache's blob after each pass of twenty into it, in bytes:%s\n", sizes.c_str());
    std::printf("  validation during the rounds: %s\n", Messages().c_str());
    CacheHeader h;
    std::memcpy(&h.headerSize, blob.data(), 4); std::memcpy(&h.headerVersion, blob.data() + 4, 4);
    std::memcpy(&h.vendorId, blob.data() + 8, 4); std::memcpy(&h.deviceId, blob.data() + 12, 4); std::memcpy(h.uuid, blob.data() + 16, 16);
    std::string hu;
    for (uint8_t b : h.uuid) { char t[4]; std::snprintf(t, sizeof t, "%02x", b); hu += t; }
    std::printf("== the blob's 32 bytes, read as the header\n");
    std::printf("  size %u, version %u, vendor 0x%x, device 0x%x\n  uuid %s\n", h.headerSize, h.headerVersion, h.vendorId, h.deviceId, hu.c_str());
    // InspectCache against this device's own header, on the blob and on altered copies.
    CacheHeader mine{};
    mine.headerSize = 32u; mine.headerVersion = 1u; mine.vendorId = p.vendorID; mine.deviceId = p.deviceID;
    std::memcpy(mine.uuid, p.pipelineCacheUUID, 16);
    std::printf("== InspectCache on the blob, and on altered copies of it\n");
    auto alter = [&](const char* what, std::vector<std::byte> b) {
        std::printf("  %-34s %s\n", what, VerdictName(InspectCache(b, mine)));
        return b;
    };
    alter("as saved", blob);
    auto v = blob; v[8] = std::byte{0x3c}; alter("vendor changed", v);
    v = blob; v[12] = std::byte{1}; alter("device changed", v);
    auto u = blob; u[31] = std::byte(uint8_t(u[31]) ^ 0xFF); alter("last uuid byte changed", u);
    alter("cut to 16 bytes", std::vector<std::byte>(blob.begin(), blob.begin() + 16));
    v = blob; v[4] = std::byte{2}; alter("header version 2", v);
    alter("100 bytes of the letter x", std::vector<std::byte>(100, std::byte{'x'}));
    gSink->Clear();
    VkResult r = VK_SUCCESS;
    VkPipelineCache foreign = Make(d, u, &r);
    std::printf("== vkCreatePipelineCache given the uuid-altered blob, not through the engine\n");
    std::printf("  result %d (%s); the cache then holds %zu bytes; validation: %s\n", int(r), r == VK_SUCCESS ? "VK_SUCCESS" : "not VK_SUCCESS",
                foreign ? Blob(d, foreign).size() : size_t(0), Messages().c_str());
    if (foreign) {
        const double t = BuildAll(gpu.device, foreign);
        std::printf("  twenty pipelines through it: %.1f ms, and it holds %zu bytes\n", t, Blob(d, foreign).size());
        vkDestroyPipelineCache(d, foreign, nullptr);
    }
    std::printf("  validation: %s\n", Messages().c_str());

    {
        const std::vector<std::byte> xs(100, std::byte{'x'});
        gSink->Clear();
        VkResult r2 = VK_SUCCESS;
        VkPipelineCache junk = Make(d, xs, &r2);
        std::printf("== vkCreatePipelineCache given 100 bytes of the letter x, not through the engine\n");
        std::printf("  result %d (%s); the cache then holds %zu bytes; validation: %s\n", int(r2), r2 == VK_SUCCESS ? "VK_SUCCESS" : "not VK_SUCCESS",
                    junk ? Blob(d, junk).size() : size_t(0), Messages().c_str());
        if (junk) vkDestroyPipelineCache(d, junk, nullptr);
    }
    // EXTERNALLY_SYNCHRONIZED on a device that did not enable pipelineCreationCacheControl (the engine does not).
    {
        gSink->Clear();
        auto c = PipelineCache::Create(gpu.device, VK_PIPELINE_CACHE_CREATE_EXTERNALLY_SYNCHRONIZED_BIT);
        std::printf("== PipelineCache::Create with EXTERNALLY_SYNCHRONIZED, the feature not enabled\n");
        std::printf("  created: %s\n  validation: %s\n", c ? "yes" : ("no: " + c.GetError().ToString()).c_str(), Messages().c_str());
    }
    {
        static VkPhysicalDeviceVulkan13Features v13{};
        v13.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES;
        v13.pipelineCreationCacheControl = VK_TRUE;
        auto withFeature = FRG::Test::MakeGpu([](DeviceBuilder& b) { b.AddExtensionStruct(&v13); });
        gSink->Clear();
        auto c = PipelineCache::Create(withFeature.device, VK_PIPELINE_CACHE_CREATE_EXTERNALLY_SYNCHRONIZED_BIT);
        std::printf("  the same, the feature asked for through DeviceBuilder::AddExtensionStruct\n");
        std::printf("  created: %s\n  validation: %s\n", c ? "yes" : ("no: " + c.GetError().ToString()).c_str(), Messages().c_str());
    }

    // The engine's PipelineCache: saved, then loaded from that file, from altered copies, from no file.
    std::printf("== SaveToFile and FromFile: what they log (I Info, W Warning; <d> a new folder)\n");
    const auto dir = std::filesystem::temp_directory_path() / "measure47";
    std::filesystem::create_directories(dir);
    const std::string tmp = dir.generic_string();
    auto logged = [&] {
        for (const auto& rec : gSink->Records()) {
            if (rec.level != LogLevel::Info && rec.level != LogLevel::Warning) continue;
            if (rec.message.find("Pipeline cache") == std::string::npos) continue;
            std::string m = rec.message;
            for (size_t at; (at = m.find(tmp)) != std::string::npos;) m.replace(at, tmp.size(), "<d>");
            std::printf("  %s %s\n", rec.level == LogLevel::Info ? "I" : "W", m.c_str());
        }
        gSink->Clear();
    };
    auto write = [](const std::filesystem::path& f, const std::vector<std::byte>& b) {
        std::ofstream(f, std::ios::binary).write(reinterpret_cast<const char*>(b.data()), std::streamsize(b.size()));
    };
    const auto saved = dir / "saved", driver = dir / "driver", other = dir / "gpu", junk = dir / "junk";
    gSink->Clear();
    {
        auto cache = PipelineCache::Create(gpu.device);
        REQUIRE(cache);
        REQUIRE(BuildAll(gpu.device, cache->Handle()) > 0.0);
        REQUIRE(cache->SaveToFile(saved));
    }
    logged();
    write(driver, u);
    auto g = blob; g[8] = std::byte{0x3c}; write(other, g);
    write(junk, std::vector<std::byte>(100, std::byte{'x'}));
    for (const auto& f : {saved, driver, other, junk, dir / "none"}) {
        auto c = PipelineCache::FromFile(gpu.device, f);
        REQUIRE(c);
        logged();
    }
    std::filesystem::remove_all(dir);
    std::printf("  validation: %s\n", Messages().c_str());
}
