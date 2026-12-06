// fixit 47a - the colleague's file. Fix this one.
// "A stale cache only costs time, so delete it before the engine sees it": LoadCache reads the file's header itself,
// compares it with this device's, and removes a file that does not match, then loads with the engine's FromFile.
#pragma once
#include <Devices/Device.hpp>
#include <Pipelines/Pipeline.hpp>

#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <vector>

// The header at the front of every saved cache.
struct SavedHeader
{
    uint32_t headerSize;
    uint32_t headerVersion;
    uint32_t vendorId;
    uint32_t deviceId;
    uint8_t  uuid[16];
};

// True when the blob was not saved by this driver on this GPU.
inline bool IsStale(const std::vector<char>& blob, const FRG::Devices::Device& device)
{
    if (blob.size() < sizeof(SavedHeader))
        return true;
    SavedHeader saved;
    std::memcpy(&saved, blob.data(), sizeof saved);
    const VkPhysicalDeviceProperties& p = device.Properties();
    return saved.headerSize != 32u || saved.headerVersion != VK_PIPELINE_CACHE_HEADER_VERSION_ONE ||
           saved.vendorId != p.vendorID || saved.deviceId != p.deviceID ||
           std::memcmp(saved.uuid, p.pipelineCacheUUID, VK_UUID_SIZE) != 0;
}

// The program's cache at start-up: a stale file is removed first, so FromFile starts empty without reading it.
inline FRG::Core::Result<FRG::Pipelines::PipelineCache> LoadCache(const FRG::Devices::Device& device, const std::filesystem::path& path)
{
    std::ifstream in(path, std::ios::binary);
    const std::vector<char> blob((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    in.close();
    if (!blob.empty() && IsStale(blob, device))
        std::filesystem::remove(path);
    return FRG::Pipelines::PipelineCache::FromFile(device, path);
}
