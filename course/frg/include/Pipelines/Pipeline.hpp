/**
 * @file    Pipeline.hpp
 * @brief   A built pipeline, its layout, and the cache that speeds rebuilding.
 * @details Design discussion: lessons/47-pipeline-caching.html
 */
#pragma once

#include <Core/Result.hpp>
#include <Core/UniqueHandle.hpp>

#include <vulkan/vulkan.h>

#include <cstdint>
#include <filesystem>
#include <span>
#include <string>

namespace FRG::Devices
{
class Device;
} // namespace FRG::Devices

namespace FRG::RayTracing
{
class RtPipelineBuilder;
} // namespace FRG::RayTracing

namespace FRG::Pipelines
{


/// @brief The 32-byte prefix every VkPipelineCache blob begins with.
struct CacheHeader final
{
    uint32_t headerSize{0u};      ///< 32 for the current version.
    uint32_t headerVersion{0u};   ///< 1 = VK_PIPELINE_CACHE_HEADER_VERSION_ONE.
    uint32_t vendorId{0u};
    uint32_t deviceId{0u};
    uint8_t  uuid[16]{};          ///< VkPhysicalDeviceProperties::pipelineCacheUUID.
};

/// @brief Why a cache blob was rejected. Useful in a log; never fatal.
enum class CacheVerdict
{
    Usable,
    TooSmall,        ///< Fewer than 32 bytes, so not even a header.
    BadHeaderSize,
    BadVersion,
    WrongVendor,     ///< Saved on another manufacturer's hardware.
    WrongDevice,     ///< Same vendor, different model.
    WrongUuid,       ///< Same device, different driver version.
};

/**
 * @brief   Judges a cache blob against the device that would load it.
 *
 * @details The specification says a cache given a blob that does not fit the
 *          device starts empty (not observable on the course's GPU, whose caches
 *          always hold the 32-byte header alone). But its rules allow only bytes that
 *          came from vkGetPipelineCacheData (VUID-VkPipelineCacheCreateInfo-initialDataSize-00769),
 *          and nothing checks that, so a file that is not a cache at all must
 *          not reach it. And the
 *          verdict lets a log say why: "saved by another driver version"
 *          rather than a slow start that never gets faster.
 *
 * @par What to check
 * Size first, then each header field in turn, in the header's order, returning
 * at the first mismatch. The UUID is the interesting one: it changes with the
 * driver (on the course's GPU it is 16 characters of text from the git commit of
 * the Mesa build, filled up with the letter a: Lesson 47, Step 3), which is why a cache
 * that worked yesterday can be foreign today.
 */
[[nodiscard]] CacheVerdict InspectCache(std::span<const std::byte> blob,
                                        const CacheHeader& device) noexcept;

/**
 * @brief   The VkPipelineCacheCreateInfo seeded with @p initialData — a blob InspectCache called Usable — and @p flags.
 *          Points into @p initialData: keep it alive.
 * @details @p flags is 0, or EXTERNALLY_SYNCHRONIZED when one thread at a time uses the cache. That flag needs Vulkan
 *          1.3's pipelineCreationCacheControl feature (VUID-VkPipelineCacheCreateInfo-pipelineCreationCacheControl-02892),
 *          which DeviceBuilder has no setter for: ask for it with a VkPhysicalDeviceVulkan13Features of yours given to
 *          DeviceBuilder::AddExtensionStruct. An app asks for it in the DeviceFeatureSet it gives App::CreateDevice:
 *          `.Require(&VkPhysicalDeviceVulkan13Features::pipelineCreationCacheControl)`.
 */
[[nodiscard]] VkPipelineCacheCreateInfo MakePipelineCacheCreateInfo(std::span<const std::byte> initialData,
                                                                    VkPipelineCacheCreateFlags flags = 0u) noexcept;

/// @brief Owns a VkPipeline and the VkPipelineLayout it was built with (Lesson 21), unless the layout was yours.
class Pipeline final
{
public:
    Pipeline() = default;
    ~Pipeline() = default;
    Pipeline(const Pipeline&)            = delete;
    Pipeline& operator=(const Pipeline&) = delete;
    Pipeline(Pipeline&&) noexcept        = default;
    Pipeline& operator=(Pipeline&&) noexcept = default;

    [[nodiscard]] VkPipeline       Handle() const noexcept;
    [[nodiscard]] VkPipelineLayout Layout() const noexcept;
    [[nodiscard]] VkPipelineBindPoint BindPoint() const noexcept;

    /// @brief Binds this pipeline into a recording command buffer.
    void Bind(VkCommandBuffer commandBuffer) const noexcept;

private:
    friend class GraphicsPipelineBuilder;
    friend class ComputePipelineBuilder;
    friend class RayTracing::RtPipelineBuilder;

    struct PipelineDeleter final
    {
        VkDevice owner{VK_NULL_HANDLE};
        void operator()(VkPipeline handle) const noexcept;
    };
    struct LayoutDeleter final
    {
        VkDevice owner{VK_NULL_HANDLE};
        void operator()(VkPipelineLayout handle) const noexcept;
    };

    Core::UniqueHandle<VkPipeline, PipelineDeleter>     pipeline_;
    Core::UniqueHandle<VkPipelineLayout, LayoutDeleter> layout_;
    VkPipelineBindPoint bindPoint_{VK_PIPELINE_BIND_POINT_GRAPHICS};
};

/**
 * @brief   Lets the driver reuse compilation work between runs.
 * @details The driver compiles SPIR-V to machine code at pipeline creation.
 *          On a hardware GPU that cost can show as a stutter the first time a game
 *          builds a pipeline (not measured in this course).
 *          A driver that keeps its compiled pipelines in the cache lets a second
 *          run, with the cache saved and loaded, skip that work. (The course's
 *          GPU keeps nothing in it: its blob is the 32-byte header alone.)
 * @warning A cache blob is valid only for the driver and device that produced
 *          it. The specification says a cache given a stale blob starts empty
 *          (not observable on the course's GPU, whose caches always hold the
 *          32-byte header alone).
 */
class PipelineCache final
{
public:
    [[nodiscard]] static Core::Result<PipelineCache> Create(const Devices::Device& device, VkPipelineCacheCreateFlags flags = 0u);

    /// @brief Creates and seeds from a previously saved blob. A bad file is not fatal.
    /**
     * @par What must hold
     * The file's bytes seed the cache only when InspectCache, judging them against this device's own header
     * (Device::Properties: vendorID, deviceID, pipelineCacheUUID), finds them Usable. Only a Usable blob reaches
     * @c vkCreatePipelineCache, through MakePipelineCacheCreateInfo: Vulkan's rules allow only bytes that came from
     * @c vkGetPipelineCacheData (VUID-VkPipelineCacheCreateInfo-initialDataSize-00769), and nothing checks that.
     * Anything else — a file that cannot be read, any other verdict, a @c vkCreatePipelineCache that fails — gives the
     * empty cache Create makes: a stale or damaged cache is a performance loss, never a reason to refuse to start.
     * @par What to log
     * Info: "Pipeline cache loaded: <full path> (1234567 bytes)". Everything else is a Warning, not an error, saying
     * why, then ": starting empty": "Pipeline cache <full path> does not exist yet" (the first run of a program never has
     * one); "... could not be read" (it exists and did not open); "... is not a pipeline cache this driver can read" (InspectCache: TooSmall, BadHeaderSize, BadVersion);
     * "... was saved on another GPU" (WrongVendor, WrongDevice); "... was saved by another driver version"
     * (WrongUuid); "... was refused by the driver" (vkCreatePipelineCache failed).
     */
    [[nodiscard]] static Core::Result<PipelineCache> FromFile(const Devices::Device& device,
                                                        const std::filesystem::path& path);

    ~PipelineCache() = default;
    PipelineCache(const PipelineCache&)            = delete;
    PipelineCache& operator=(const PipelineCache&) = delete;
    PipelineCache(PipelineCache&&) noexcept        = default;
    PipelineCache& operator=(PipelineCache&&) noexcept = default;

    [[nodiscard]] VkPipelineCache Handle() const noexcept;

    /// @brief Writes the cache out. Call at shutdown.
    /// @par What to log
    /// Info: "Pipeline cache saved: <full path> (1234567 bytes)". A failure — a folder that cannot be written — once.
    [[nodiscard]] Core::Result<void> SaveToFile(const std::filesystem::path& path) const;

private:
    PipelineCache() = default;

    struct CacheDeleter final
    {
        VkDevice owner{VK_NULL_HANDLE};
        void operator()(VkPipelineCache handle) const noexcept;
    };

    Core::UniqueHandle<VkPipelineCache, CacheDeleter> cache_;
    VkDevice device_{VK_NULL_HANDLE};   ///< SaveToFile needs it; the deleter's copy is private to UniqueHandle.
};

} // namespace FRG::Pipelines