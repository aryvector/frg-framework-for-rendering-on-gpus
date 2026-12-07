/**
 * @file    Test47Cache.cpp
 * @brief   Lesson 47. Judging a pipeline cache blob, creating, saving and loading a cache, and building through it.
 */
#include "GpuDevice.hpp"
#include "Test21Spirv.hpp"
#include <Pipelines/GraphicsPipelineBuilder.hpp>
#include <Core/Log.hpp>
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <memory>
#include <vector>
#include "TestSupport.hpp"
#include <Pipelines/Pipeline.hpp>

#include <array>
#include <cstring>

using namespace FRG::Core;
using namespace FRG::Devices;
using namespace FRG::Shaders;
using namespace FRG::Pipelines;

TEST_SUITE("L47")
{

static CacheHeader DeviceHeader()
{
    CacheHeader header;
    header.headerSize = 32u;
    header.headerVersion = 1u;
    header.vendorId = 0x10DEu;
    header.deviceId = 0x2484u;
    for (int i = 0; i < 16; ++i) { header.uuid[i] = static_cast<uint8_t>(i); }
    return header;
}

static std::array<std::byte, 64> BlobFrom(const CacheHeader& header)
{
    std::array<std::byte, 64> blob{};
    std::memcpy(blob.data(), &header.headerSize, 4);
    std::memcpy(blob.data() + 4, &header.headerVersion, 4);
    std::memcpy(blob.data() + 8, &header.vendorId, 4);
    std::memcpy(blob.data() + 12, &header.deviceId, 4);
    std::memcpy(blob.data() + 16, header.uuid, 16);
    return blob;
}

FRG_TEST("A blob from this device is usable",
         "The ordinary path: the blob this program saved last time, on this GPU, with this driver.",
         "Every field matches, so return Usable.")
{
    const auto device = DeviceHeader();
    const auto blob = BlobFrom(device);
    CHECK(InspectCache(blob, device) == CacheVerdict::Usable);
}

FRG_TEST("A blob too short to hold a header is rejected",
         "A truncated or empty file, as a save cut short would leave. Reading a "
         "header field from it would read past its end.",
         "The header is 32 bytes. Fewer than that cannot be valid, and the "
         "check must happen before any read.")
{
    const auto device = DeviceHeader();
    std::array<std::byte, 8> tiny{};
    CHECK(InspectCache(tiny, device) == CacheVerdict::TooSmall);
    const auto full = BlobFrom(device);
    CHECK(InspectCache(std::span<const std::byte>(full.data(), 31u), device) == CacheVerdict::TooSmall);
    CHECK(InspectCache({}, device) == CacheVerdict::TooSmall);
}

FRG_TEST("A blob from another vendor is rejected",
         "A cache copied from another machine, bundled with a build, say. Its "
         "compiled code is for another manufacturer's hardware.",
         "Compare vendorId before deviceId; the message is more useful.")
{
    const auto device = DeviceHeader();
    auto other = device; other.vendorId = 0x1002u;
    CHECK(InspectCache(BlobFrom(other), device) == CacheVerdict::WrongVendor);
    other.deviceId = 0x73BFu;                    // another vendor's card is another model too: the vendor is named
    CHECK(InspectCache(BlobFrom(other), device) == CacheVerdict::WrongVendor);
}

FRG_TEST("A blob from a different model of the same vendor is rejected",
         "Two machines in the same office, same manufacturer, different card. "
         "The blob looks plausible and the compiled code is not portable.",
         "vendorId matches, deviceId does not.")
{
    const auto device = DeviceHeader();
    auto other = device; other.deviceId = 0x1F82u;
    CHECK(InspectCache(BlobFrom(other), device) == CacheVerdict::WrongDevice);
}

FRG_TEST("A blob from an older driver on the same device is rejected",
         "The rejection that surprises: the hardware is identical and the cache "
         "is still foreign, because the driver that produced it is another "
         "version. On the course's GPU the UUID is text taken from the driver's "
         "git commit (Lesson 47, Step 3).",
         "The UUID is 16 bytes and differs across driver versions. Compare all "
         "of it.")
{
    const auto device = DeviceHeader();
    for (int i : {0, 7, 15})
    {
        auto other = device; other.uuid[i] ^= 0xFFu;
        CHECK_MESSAGE(InspectCache(BlobFrom(other), device) == CacheVerdict::WrongUuid, "uuid byte " << i << " changed");
    }
}

FRG_TEST("A bad header size or version is named before vendor, device or UUID",
         "Vulkan names one header version today, VK_PIPELINE_CACHE_HEADER_VERSION_ONE. "
         "Another version could lay the later fields out differently, and reading "
         "them as version one's would be meaningless.",
         "Check headerSize and headerVersion first, and return before touching "
         "vendor or device.")
{
    const auto device = DeviceHeader();
    auto other = device; other.headerVersion = 99u;
    CHECK(InspectCache(BlobFrom(other), device) == CacheVerdict::BadVersion);
    auto wrongSize = device; wrongSize.headerSize = 16u;
    CHECK(InspectCache(BlobFrom(wrongSize), device) == CacheVerdict::BadHeaderSize);
    auto everything = device;                    // every field wrong: the first in the header's order is the one named
    everything.headerSize = 16u; everything.headerVersion = 99u; everything.vendorId = 0x1002u; everything.uuid[0] ^= 0xFFu;
    CHECK(InspectCache(BlobFrom(everything), device) == CacheVerdict::BadHeaderSize);
    everything.headerSize = 32u;
    CHECK(InspectCache(BlobFrom(everything), device) == CacheVerdict::BadVersion);
}

FRG_TEST("A blob of exactly the header size and nothing else is usable",
         "An empty but valid cache — what you get from saving before any "
         "pipeline was created. It should load and simply contain nothing.",
         "32 bytes is enough. Do not require payload.")
{
    const auto device = DeviceHeader();
    const auto full = BlobFrom(device);
    const std::span<const std::byte> exact{full.data(), 32u};
    CHECK(InspectCache(exact, device) == CacheVerdict::Usable);
}


FRG_TEST("MakePipelineCacheCreateInfo points at the blob and keeps the flags",
         "The blob InspectCache called usable seeds the new cache; EXTERNALLY_SYNCHRONIZED says one thread at a time "
         "uses it, so the driver may skip its own locking (on a device with the pipelineCreationCacheControl feature).",
         "initialDataSize and pInitialData from the span, 0 and null for an empty one; flags as given.")
{
    const std::byte blob[48]{};
    const auto i = MakePipelineCacheCreateInfo(blob, VK_PIPELINE_CACHE_CREATE_EXTERNALLY_SYNCHRONIZED_BIT);
    CHECK(i.sType == VK_STRUCTURE_TYPE_PIPELINE_CACHE_CREATE_INFO);
    CHECK(i.initialDataSize == 48u);
    CHECK(i.pInitialData == blob);
    CHECK(i.flags == VK_PIPELINE_CACHE_CREATE_EXTERNALLY_SYNCHRONIZED_BIT);
    CHECK(MakePipelineCacheCreateInfo({}).initialDataSize == 0u);
    CHECK(MakePipelineCacheCreateInfo({}).pInitialData == nullptr);
    CHECK(MakePipelineCacheCreateInfo({}).flags == 0u);
}

// ------------------------------------------------------------------ the cache on the GPU

namespace {
Result<Pipeline> BuildWith(const Device& device, const PipelineCache& cache)
{
    return GraphicsPipelineBuilder()
        .AddShader(std::span<const uint32_t>(test21::k_fullscreen_vert), ShaderStage::Vertex)
        .AddShader(std::span<const uint32_t>(test21::k_push_frag), ShaderStage::Fragment)
        .AddPushConstantRange(VK_SHADER_STAGE_FRAGMENT_BIT, 0u, 16u).SetCullMode(CullMode::None)
        .AddColorAttachment(VK_FORMAT_R8G8B8A8_UNORM).SetCache(cache).Build(device);
}
std::vector<std::byte> ReadAll(const std::filesystem::path& p)
{
    std::ifstream f(p, std::ios::binary);
    std::vector<char> raw((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
    std::vector<std::byte> out(raw.size());
    std::transform(raw.begin(), raw.end(), out.begin(), [](char c) { return std::byte(c); });
    return out;
}
} // namespace

FRG_TEST("Create makes an empty cache, which holds its header",
         "An empty cache is where every program starts, the first time: pipelines built through it fill it, if the "
         "driver keeps anything (the course's GPU keeps nothing: 32 bytes, the header alone).",
         "A null Handle() means Create did not call vkCreatePipelineCache with MakePipelineCacheCreateInfo({}, flags), or "
         "did not keep the handle; no validation error for EXTERNALLY_SYNCHRONIZED, that the flags never reached Vulkan; "
         "another validation error at the end, that CacheDeleter does not destroy the cache.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto gpu = FRG::Test::MakeGpu();
        auto cache = PipelineCache::Create(gpu.device);
        REQUIRE_MESSAGE(cache, "no cache: " << (cache ? "" : cache.GetError().Detail()));
        REQUIRE(cache->Handle() != VK_NULL_HANDLE);
        size_t size = 0;
        CHECK(vkGetPipelineCacheData(gpu.device.Handle(), cache->Handle(), &size, nullptr) == VK_SUCCESS);
        CHECK_MESSAGE(size >= 32u, "an empty cache's data is " << size << " bytes, not even its 32-byte header");
        PipelineCache moved = std::move(cache).Value();
        CHECK(moved.Handle() != VK_NULL_HANDLE);
        // The flags reach Vulkan: EXTERNALLY_SYNCHRONIZED on a device without pipelineCreationCacheControl is the one
        // validation error 02892 (Lesson 47, Step 7), when the layer is there to see it.
        if (FRG::Test::ValidationLayerAvailable())
        {
            auto quiet = std::make_shared<MemorySink>();   // the expected error, kept out of the console
            Log::AddSink(quiet);
            const FRG::Test::ValidationWatch flagged;
            auto synced = PipelineCache::Create(gpu.device, VK_PIPELINE_CACHE_CREATE_EXTERNALLY_SYNCHRONIZED_BIT);
            Log::ClearSinks();
            CHECK_MESSAGE(flagged.New() == 1u, "Create with EXTERNALLY_SYNCHRONIZED on a device without the feature: "
                                                   << flagged.New() << " validation errors, not 1 (are the flags passed on?)");
            CHECK_MESSAGE(::FRG::Core::LastValidationErrorOnThisThread().find("02892") != std::string::npos, ::FRG::Core::LastValidationErrorOnThisThread());
        }
    }
    CHECK_MESSAGE(watch.New() == (FRG::Test::ValidationLayerAvailable() ? 1u : 0u), "validation errors other than the one asked for");
}

FRG_TEST("A saved cache carries this device's identity",
         "A cache is valid only for the driver and GPU that wrote it. Its header says which - and that is what lets a loader "
         "say \"saved by another driver version\" instead of stuttering mysteriously.",
         "A header that does not match this device means SaveToFile wrote something other than vkGetPipelineCacheData's "
         "bytes: the first 32 are the header Vulkan itself wrote.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    const std::filesystem::path file = std::filesystem::temp_directory_path() / "frg_test47_identity.cache";
    {
        auto gpu = FRG::Test::MakeGpu();
        auto cache = PipelineCache::Create(gpu.device);
        REQUIRE(cache);
        auto sink = std::make_shared<MemorySink>();
        Log::AddSink(sink);
        const auto saved = cache->SaveToFile(file);
        Log::ClearSinks();
        REQUIRE_MESSAGE(saved, "SaveToFile failed: " << (saved ? "" : saved.GetError().Detail()));
        const auto records = sink->Records();
        CHECK_MESSAGE(std::any_of(records.begin(), records.end(), [](const LogRecord& r) {
            return r.level == LogLevel::Info && r.message.rfind("Pipeline cache saved: ", 0) == 0 && r.message.find(" bytes)") != std::string::npos; }),
                      "no Info line \"Pipeline cache saved: <path> (N bytes)\"");
        const VkPhysicalDeviceProperties& props = gpu.device.Properties();
        CacheHeader here;
        here.headerSize = 32u; here.headerVersion = 1u; here.vendorId = props.vendorID; here.deviceId = props.deviceID;
        std::copy(std::begin(props.pipelineCacheUUID), std::end(props.pipelineCacheUUID), std::begin(here.uuid));
        const std::vector<std::byte> blob = ReadAll(file);
        CHECK_MESSAGE(InspectCache(blob, here) == CacheVerdict::Usable, "the saved blob does not describe this device");
    }
    std::filesystem::remove(file);
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("A cache that cannot be written is an error, logged once",
         "A folder that does not exist, or one the program may not write to: the next run starts empty, and the person "
         "reading the log should know why, once.",
         "A success here means SaveToFile did not check that the file opened and the bytes were written; two Error "
         "records, that SaveToFile logged it twice (in fail and again before returning, say).")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    const std::filesystem::path file = std::filesystem::temp_directory_path() / "frg_test47_no_such_folder" / "x.cache";
    std::filesystem::remove_all(file.parent_path());
    {
        auto gpu = FRG::Test::MakeGpu();
        auto cache = PipelineCache::Create(gpu.device);
        REQUIRE(cache);
        auto sink = std::make_shared<MemorySink>();
        Log::AddSink(sink);
        const auto saved = cache->SaveToFile(file);
        Log::ClearSinks();
        CHECK_MESSAGE(!saved, "SaveToFile into a folder that does not exist succeeded");
        if (!saved)
        {
            CHECK(saved.GetError().Code() == ErrorCode::FileNotFound);
            CHECK_MESSAGE(saved.GetError().Detail().find("frg_test47_no_such_folder") != std::string::npos,
                          "the error does not name the file: " << saved.GetError().Detail());
        }
        const auto records = sink->Records();
        CHECK_MESSAGE(std::count_if(records.begin(), records.end(), [](const LogRecord& r) { return r.level == LogLevel::Error; }) == 1,
                      "not exactly one Error record for the failed save");
    }
    CHECK(!std::filesystem::exists(file));
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("A missing or foreign cache file only warns, and starts empty",
         "The first run of every program has no cache file, and a driver update can make every old one foreign. Neither may "
         "stop the program - it runs a little slower once, that is all.",
         "An error returned here means FromFile propagated a missing file or a rejected blob: log a Warning, and create an "
         "empty cache instead.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    const std::filesystem::path junk = std::filesystem::temp_directory_path() / "frg_test47_junk.cache";
    std::ofstream(junk, std::ios::binary) << std::string(100, 'x');
    {
        auto gpu = FRG::Test::MakeGpu();
        auto sink = std::make_shared<MemorySink>();
        Log::AddSink(sink);
        auto missing = PipelineCache::FromFile(gpu.device, std::filesystem::temp_directory_path() / "frg_no_such.cache");
        auto foreign = PipelineCache::FromFile(gpu.device, junk);
        Log::ClearSinks();
        CHECK_MESSAGE(missing, "a missing cache file stopped creation: " << (missing ? "" : missing.GetError().Detail()));
        CHECK_MESSAGE(foreign, "a foreign cache file stopped creation: " << (foreign ? "" : foreign.GetError().Detail()));
        const auto records = sink->Records();
        CHECK_MESSAGE(std::count_if(records.begin(), records.end(), [](const LogRecord& r) { return r.level == LogLevel::Warning; }) >= 2,
                      "not a Warning for each of the two files");
        CHECK_MESSAGE(std::none_of(records.begin(), records.end(), [](const LogRecord& r) { return r.level >= LogLevel::Error; }), "an unusable cache file was logged as an error");
        if (missing) CHECK(missing->Handle() != VK_NULL_HANDLE);
        if (foreign) CHECK(foreign->Handle() != VK_NULL_HANDLE);
    }
    std::filesystem::remove(junk);
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("A rejected cache file's warning says why",
         "\"Starting empty\" alone leaves the reader to guess; the reason says what to do: nothing on a first run, nothing "
         "after a driver update, and look at the file when it is not a cache at all.",
         "One sentence a verdict: WrongUuid is another driver version; WrongVendor and WrongDevice another GPU; the rest "
         "(TooSmall, BadHeaderSize, BadVersion) not a pipeline cache this driver can read. The path in every line is "
         "std::filesystem::absolute(path), so a relative one says which folder. A file that is there but does not open says "
         "\"could not be read\", not \"does not exist yet\" (not tested: see Lesson 47, Step 12).")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    const auto dir = std::filesystem::temp_directory_path();
    const std::filesystem::path saved = dir / "frg_test47_saved.cache", driver = dir / "frg_test47_driver.cache",
                                gpuFile = dir / "frg_test47_gpu.cache", junk = dir / "frg_test47_junk2.cache",
                                modelFile = dir / "frg_test47_model.cache", shortFile = dir / "frg_test47_short.cache";
    {
        auto gpu = FRG::Test::MakeGpu();
        auto cache = PipelineCache::Create(gpu.device);
        REQUIRE(cache);
        REQUIRE(cache->SaveToFile(saved));
        std::vector<std::byte> blob = ReadAll(saved);
        REQUIRE(blob.size() >= 32u);
        auto write = [](const std::filesystem::path& f, const std::vector<std::byte>& b) {
            std::ofstream(f, std::ios::binary).write(reinterpret_cast<const char*>(b.data()), std::streamsize(b.size()));
        };
        auto other = blob; other[31] = std::byte(uint8_t(other[31]) ^ 0xFFu); write(driver, other);   // the uuid's last byte
        other = blob; other[8] = std::byte(uint8_t(other[8]) ^ 0x01u); write(gpuFile, other);          // the vendor
        other = blob; other[12] = std::byte(uint8_t(other[12]) ^ 0x01u); write(modelFile, other);      // the device
        write(shortFile, std::vector<std::byte>(blob.begin(), blob.begin() + 16));                     // cut short
        std::ofstream(junk, std::ios::binary) << std::string(100, 'x');
        auto sink = std::make_shared<MemorySink>();
        Log::AddSink(sink);
        auto warningFor = [&](const std::filesystem::path& f) {
            sink->Clear();
            auto c = PipelineCache::FromFile(gpu.device, f);
            CHECK_MESSAGE(c, f.filename().string() << " stopped creation");
            for (const auto& r : sink->Records()) if (r.level == LogLevel::Warning) return r.message;
            return std::string("no warning");
        };
        const std::string d = warningFor(driver), g = warningFor(gpuFile), j = warningFor(junk), m = warningFor(dir / "frg_no_such.cache"),
                          model = warningFor(modelFile), cut = warningFor(shortFile);
        // A relative path: the Warning names the file in full, from the folder the program runs in.
        const auto here = std::filesystem::current_path();
        std::filesystem::current_path(dir);
        const std::string relative = warningFor("frg_test47_driver.cache");
        std::filesystem::current_path(here);
        Log::ClearSinks();
        CHECK_MESSAGE(model.find("was saved on another GPU: starting empty") != std::string::npos, "another model: " << model);
        CHECK_MESSAGE(cut.find("is not a pipeline cache this driver can read: starting empty") != std::string::npos, "16 bytes: " << cut);
        CHECK_MESSAGE(relative.find(std::filesystem::absolute(driver).generic_string()) != std::string::npos,
                      "a relative path, not made absolute: " << relative);
        CHECK_MESSAGE(d.find("was saved by another driver version: starting empty") != std::string::npos, "another driver: " << d);
        CHECK_MESSAGE(g.find("was saved on another GPU: starting empty") != std::string::npos, "another GPU: " << g);
        CHECK_MESSAGE(j.find("is not a pipeline cache this driver can read: starting empty") != std::string::npos, "100 bytes of x: " << j);
        CHECK_MESSAGE(m.find("does not exist yet: starting empty") != std::string::npos, "no file: " << m);
    }
    for (const auto& f : {saved, driver, gpuFile, junk, modelFile, shortFile}) std::filesystem::remove(f);
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("SetCache records the cache a pipeline is built through",
         "The cache reaches vkCreateGraphicsPipelines through the description; either the engine's PipelineCache or a "
         "VkPipelineCache of your own.",
         "Both overloads set desc_.cache; the PipelineCache one passes its Handle() to the other. Without SetCache it "
         "stays VK_NULL_HANDLE: no cache.")
{
    const auto raw = reinterpret_cast<VkPipelineCache>(uintptr_t(0x47));
    CHECK(GraphicsPipelineBuilder().SetCache(raw).Desc().cache == raw);
    CHECK(GraphicsPipelineBuilder().Desc().cache == VK_NULL_HANDLE);
    FRG_REQUIRE_GPU();
    auto gpu = FRG::Test::MakeGpu();
    auto cache = PipelineCache::Create(gpu.device);
    REQUIRE(cache);
    CHECK(GraphicsPipelineBuilder().SetCache(*cache).Desc().cache == cache->Handle());
}

FRG_TEST("A cache is saved, loaded, and used again",
         "On a driver that keeps its compiled pipelines in the cache, saving it at shutdown and loading it at start-up "
         "is how the second run of a program skips that work. The whole path, end to end, through both SetCache.",
         "No file, or an empty one, means SaveToFile did not ask vkGetPipelineCacheData twice - size, then data. A failed "
         "load, or a Warning, means FromFile refused the file it just saved: compare HeaderOf with the header SaveToFile "
         "wrote. A pipeline that does not build, that SetCache does not reach the description. (Whether the bytes reach "
         "vkCreatePipelineCache cannot be tested on the course's GPU: every cache there holds 32 bytes.)")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    const std::filesystem::path file = std::filesystem::temp_directory_path() / "frg_test47.cache";
    {
        auto gpu = FRG::Test::MakeGpu();
        auto cache = PipelineCache::Create(gpu.device);
        REQUIRE_MESSAGE(cache, "no cache: " << (cache ? "" : cache.GetError().Detail()));
        CHECK(cache->Handle() != VK_NULL_HANDLE);
        CHECK(GraphicsPipelineBuilder().SetCache(*cache).Desc().cache == cache->Handle());
        REQUIRE_MESSAGE(BuildWith(gpu.device, *cache), "a pipeline did not build through the cache");
        REQUIRE_MESSAGE(cache->SaveToFile(file), "SaveToFile failed");
        CHECK_MESSAGE(std::filesystem::file_size(file) >= 32u, "the saved cache is " << std::filesystem::file_size(file) << " bytes - not even a header");
        auto sink = std::make_shared<MemorySink>();
        Log::AddSink(sink);
        auto loaded = PipelineCache::FromFile(gpu.device, file);
        Log::ClearSinks();
        REQUIRE_MESSAGE(loaded, "FromFile failed on the file just saved");
        const auto records = sink->Records();
        const std::string size = "(" + std::to_string(std::filesystem::file_size(file)) + " bytes)";
        CHECK_MESSAGE(std::any_of(records.begin(), records.end(), [&](const LogRecord& r) {
            return r.level == LogLevel::Info && r.message.rfind("Pipeline cache loaded: ", 0) == 0 && r.message.find(size) != std::string::npos; }),
                      "no Info line \"Pipeline cache loaded: <path> " << size << "\"");
        CHECK_MESSAGE(std::none_of(records.begin(), records.end(), [](const LogRecord& r) { return r.level == LogLevel::Warning; }),
                      "a Warning loading the file just saved");
        CHECK_MESSAGE(BuildWith(gpu.device, *loaded), "a pipeline did not build through the loaded cache");
    }
    std::filesystem::remove(file);
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

} // TEST_SUITE
