#include "Pch.hpp"   // the standard library, for this module (frg/src/Pipelines/Pch.hpp)
#include <Pipelines/Pipeline.hpp>

#include <Devices/Device.hpp>
#include <Core/Log.hpp>

using namespace FRG::Core;
using namespace FRG::Devices;

namespace FRG::Pipelines
{
//@@ step 10
FRG_LOG_CATEGORY_FILE(Pipeline)   // inside the module's namespace, above the first function that logs
//@@ end

// Lesson 21's Pipeline functions stay as you wrote them there.

//@@ step 9
CacheVerdict InspectCache(std::span<const std::byte> blob, const CacheHeader& device) noexcept
{
    // Size first: every read below is inside the first 32 bytes.
    if (blob.size() < 32u)
        return CacheVerdict::TooSmall;
    // The fields are copied out, not cast to: the bytes of a file need not be aligned for a uint32_t.
    CacheHeader saved;
    std::memcpy(&saved.headerSize, blob.data(), 4u);
    std::memcpy(&saved.headerVersion, blob.data() + 4u, 4u);
    std::memcpy(&saved.vendorId, blob.data() + 8u, 4u);
    std::memcpy(&saved.deviceId, blob.data() + 12u, 4u);
    std::memcpy(saved.uuid, blob.data() + 16u, 16u);
    // Then field by field, in the header's own order, stopping at the first that differs.
    if (saved.headerSize != device.headerSize)
        return CacheVerdict::BadHeaderSize;
    if (saved.headerVersion != device.headerVersion)
        return CacheVerdict::BadVersion;
    if (saved.vendorId != device.vendorId)
        return CacheVerdict::WrongVendor;
    if (saved.deviceId != device.deviceId)
        return CacheVerdict::WrongDevice;
    if (std::memcmp(saved.uuid, device.uuid, 16u) != 0)
        return CacheVerdict::WrongUuid;
    return CacheVerdict::Usable;
}
//@@ end

//@@ step 10
VkPipelineCacheCreateInfo MakePipelineCacheCreateInfo(std::span<const std::byte> initialData,
                                                      VkPipelineCacheCreateFlags flags) noexcept
{
    VkPipelineCacheCreateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_PIPELINE_CACHE_CREATE_INFO;
    info.flags = flags;
    info.initialDataSize = initialData.size();   // 0: the cache starts empty
    info.pInitialData = initialData.data();      // null for an empty span
    return info;
}

void PipelineCache::CacheDeleter::operator()(VkPipelineCache handle) const noexcept
{
    if (handle != VK_NULL_HANDLE && owner != VK_NULL_HANDLE)
        vkDestroyPipelineCache(owner, handle, nullptr);
}

VkPipelineCache PipelineCache::Handle() const noexcept
{
    return cache_.Get();
}

Result<PipelineCache> PipelineCache::Create(const Device& device, VkPipelineCacheCreateFlags flags)
{
    const VkPipelineCacheCreateInfo info = MakePipelineCacheCreateInfo({}, flags);
    VkPipelineCache handle = VK_NULL_HANDLE;
    if (const VkResult result = vkCreatePipelineCache(device.Handle(), &info, nullptr, &handle); result < 0)
    {
        Error error(ErrorCode::VulkanCallFailed, "vkCreatePipelineCache", result);
        LogError() << LogCategory() << error << End();
        return error;
    }
    PipelineCache out;
    out.cache_ = UniqueHandle<VkPipelineCache, CacheDeleter>(handle, CacheDeleter{device.Handle()});
    out.device_ = device.Handle();   // SaveToFile asks this device for the data
    return out;
}
//@@ end

//@@ step 11
Result<void> PipelineCache::SaveToFile(const std::filesystem::path& path) const
{
    const std::string full = std::filesystem::absolute(path).generic_string();
    auto fail = [&](Error error) -> Result<void> {
        LogError() << LogCategory() << error << End();   // logged once, here
        return error;
    };
    // Twice: the size, then the bytes. Any bytes written are valid to load, even when VK_INCOMPLETE says the cache
    // grew between the two calls (another thread still building through it).
    size_t size = 0;
    if (const VkResult result = vkGetPipelineCacheData(device_, cache_.Get(), &size, nullptr); result < 0)
        return fail(Error(ErrorCode::VulkanCallFailed, "vkGetPipelineCacheData", result));
    std::vector<char> bytes(size);
    if (const VkResult result = vkGetPipelineCacheData(device_, cache_.Get(), &size, bytes.data()); result < 0)
        return fail(Error(ErrorCode::VulkanCallFailed, "vkGetPipelineCacheData", result));
    std::ofstream out(path, std::ios::binary);
    if (!out || !out.write(bytes.data(), static_cast<std::streamsize>(size)))
        return fail(Error(ErrorCode::FileNotFound, "could not write the pipeline cache to " + full));
    LogInfo() << LogCategory() << "Pipeline cache saved: " << full << " (" << size << " bytes)" << End();
    return {};
}
//@@ end

//@@ step 12
namespace
{
// The header this device writes, and so the one a blob must carry to be loaded here.
CacheHeader HeaderOf(const Device& device)
{
    const VkPhysicalDeviceProperties& properties = device.Properties();
    CacheHeader header;
    header.headerSize = 32u;
    header.headerVersion = VK_PIPELINE_CACHE_HEADER_VERSION_ONE;
    header.vendorId = properties.vendorID;
    header.deviceId = properties.deviceID;
    std::memcpy(header.uuid, properties.pipelineCacheUUID, VK_UUID_SIZE);
    return header;
}

// Why a blob this device cannot use is not used: one sentence a verdict.
const char* WhyNot(CacheVerdict verdict)
{
    switch (verdict)
    {
    case CacheVerdict::WrongUuid: return "was saved by another driver version";
    case CacheVerdict::WrongVendor:
    case CacheVerdict::WrongDevice: return "was saved on another GPU";
    default: return "is not a pipeline cache this driver can read";   // TooSmall, BadHeaderSize, BadVersion
    }
}
} // namespace

Result<PipelineCache> PipelineCache::FromFile(const Device& device, const std::filesystem::path& path)
{
    const std::string full = std::filesystem::absolute(path).generic_string();
    std::ifstream in(path, std::ios::binary);
    if (!in)
    {
        // Not opened: missing, as on a first run, or there and not readable, which is worth telling apart.
        std::error_code ignored;
        const char* why = std::filesystem::exists(path, ignored) ? "could not be read" : "does not exist yet";
        LogWarning() << LogCategory() << "Pipeline cache " << full << " " << why << ": starting empty" << End();
        return Create(device);
    }
    const std::vector<char> bytes((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    const std::span<const std::byte> blob = std::as_bytes(std::span(bytes));
    if (const CacheVerdict verdict = InspectCache(blob, HeaderOf(device)); verdict != CacheVerdict::Usable)
    {
        LogWarning() << LogCategory() << "Pipeline cache " << full << " " << WhyNot(verdict) << ": starting empty" << End();
        return Create(device);
    }
    const VkPipelineCacheCreateInfo info = MakePipelineCacheCreateInfo(blob);
    VkPipelineCache handle = VK_NULL_HANDLE;
    if (vkCreatePipelineCache(device.Handle(), &info, nullptr, &handle) < 0)
    {
        LogWarning() << LogCategory() << "Pipeline cache " << full << " was refused by the driver: starting empty" << End();
        return Create(device);
    }
    PipelineCache out;
    out.cache_ = UniqueHandle<VkPipelineCache, CacheDeleter>(handle, CacheDeleter{device.Handle()});
    out.device_ = device.Handle();
    LogInfo() << LogCategory() << "Pipeline cache loaded: " << full << " (" << bytes.size() << " bytes)" << End();
    return out;
}
//@@ end
} // namespace FRG::Pipelines
