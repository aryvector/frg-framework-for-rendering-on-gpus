/**
 * @file    Capture.hpp
 * @brief   Writing any image of a frame to a PNG, beside the target's capture: a shadow map, a multisampled image after
 *          its resolve, a compute shader's output. What an app asks for with Frame::Capture, and what the framework
 *          does with each request after the captured frame.
 * @details Design discussion: lessons/37-frame-pacing.html
 *
 *          The target's capture (Lesson 37, Step 20) reads one format, the target's. An app's own images come in
 *          others, so the bytes are first turned into the PNG's 8-bit RGBA (CaptureToRgba8):
 *          - R8G8B8A8_UNORM and _SRGB: as stored. B8G8R8A8_UNORM and _SRGB: B and R swapped.
 *          - R16G16B16A16_SFLOAT, R32G32B32A32_SFLOAT: red, green and blue clamped to 0 to 1, times 255, rounded. As
 *            stored: no tone mapping and no sRGB encoding, so a linear colour looks darker than on screen. Alpha is
 *            written 255: a float image's alpha is often left 0 (lighting results, G-buffers), and a transparent PNG
 *            looks empty in most viewers. The 8-bit formats keep their alpha, as the target's own capture does.
 *          - R32_SFLOAT: grey, clamped as above; alpha 255.
 *          - D16_UNORM, D32_SFLOAT, and the depth of D24_UNORM_S8_UINT, X8_D24_UNORM_PACK32 and D32_SFLOAT_S8_UINT:
 *            grey, the image's nearest depth black and its farthest white (stretched, so a shadow map's small range
 *            shows); an image of one depth is that depth times 255. The range is logged.
 *          Any other format is refused (NotSupported), naming the format and this list.
 *
 *          Given: nothing here is yours to write. Lesson 37's runner calls CaptureFileFor and CaptureImage once per
 *          request (CaptureRequest is in Framework/App.hpp, beside Frame). App.hpp does not include this header, so an app
 *          compiles stb_image (through Common/Png.hpp) only if it includes this header itself.
 */
#pragma once

#include <Commands/Command.hpp>
#include <Common/Png.hpp>
#include <Core/Log.hpp>
#include <Core/Result.hpp>
#include <Core/VkNames.hpp>
#include <Devices/Device.hpp>
#include <Framework/App.hpp>
#include <GpuMemory/MemoryAllocator.hpp>
#include <Resources/Buffer.hpp>
#include <Resources/Image.hpp>

#include <vulkan/vulkan.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <span>
#include <string>
#include <utility>
#include <vector>

namespace FRG::Framework
{

/// @brief   Whether @p format is one CaptureToRgba8 reads as depth (the copy then takes the depth aspect). Given.
[[nodiscard]] inline bool IsCapturedAsDepth(VkFormat format) noexcept
{
    return format == VK_FORMAT_D16_UNORM || format == VK_FORMAT_D32_SFLOAT || format == VK_FORMAT_D24_UNORM_S8_UINT ||
           format == VK_FORMAT_X8_D24_UNORM_PACK32 || format == VK_FORMAT_D32_SFLOAT_S8_UINT;
}

/// @brief   The bytes one texel of @p format takes in a copy to a buffer (of the depth aspect, for a depth format); 0 for a
///          format CaptureToRgba8 refuses. Given.
[[nodiscard]] inline uint32_t CaptureTexelBytes(VkFormat format) noexcept
{
    switch (format)
    {
        case VK_FORMAT_R8G8B8A8_UNORM: case VK_FORMAT_R8G8B8A8_SRGB:
        case VK_FORMAT_B8G8R8A8_UNORM: case VK_FORMAT_B8G8R8A8_SRGB:
        case VK_FORMAT_R32_SFLOAT:
        case VK_FORMAT_D32_SFLOAT: case VK_FORMAT_D32_SFLOAT_S8_UINT:   // the depth aspect alone: 4 bytes a texel
        case VK_FORMAT_D24_UNORM_S8_UINT: case VK_FORMAT_X8_D24_UNORM_PACK32:   // 24 bits in the low bits of 4 bytes
            return 4u;
        case VK_FORMAT_D16_UNORM: return 2u;
        case VK_FORMAT_R16G16B16A16_SFLOAT: return 8u;
        case VK_FORMAT_R32G32B32A32_SFLOAT: return 16u;
        default: return 0u;
    }
}

/// @brief   A 16-bit float's value (IEEE 754 binary16: 1 sign bit, 5 exponent bits, 10 mantissa bits). Given.
[[nodiscard]] inline float HalfToFloat(uint16_t h) noexcept
{
    const float sign = (h & 0x8000u) != 0u ? -1.f : 1.f;
    const int exponent = (h >> 10) & 0x1f;
    const int mantissa = h & 0x3ff;
    if (exponent == 0) return sign * std::ldexp(static_cast<float>(mantissa), -24);                  // zero, subnormal
    if (exponent == 31) return mantissa == 0 ? sign * INFINITY : NAN;
    return sign * std::ldexp(static_cast<float>(mantissa + 1024), exponent - 25);
}

/// @brief   @p v clamped to 0 to 1, times 255, rounded; NaN gives 0. Given.
[[nodiscard]] inline uint8_t UnitToByte(float v) noexcept
{
    if (!(v > 0.f)) return 0u;
    if (v >= 1.f) return 255u;
    return static_cast<uint8_t>(std::lround(v * 255.f));
}

/// The PNG's pixels, and for a depth image the range that was stretched to black and white.
struct CapturePixels final
{
    std::vector<uint8_t> rgba;                         ///< width x height x 4 bytes, rows top to bottom
    bool                 depth{false};
    float                nearest{0.f}, farthest{0.f};  ///< a depth image's smallest and largest depth
};

/**
 * @brief   @p texels, @p width x @p height texels of @p format as a copy to a buffer lays them out (tightly packed, rows
 *          top to bottom), turned into 8-bit RGBA as the file's @details say. Given.
 * @return  NotSupported for a format not in that list; InvalidArgument when @p texels is not width x height x
 *          CaptureTexelBytes(format) bytes. Neither is logged here.
 */
[[nodiscard]] inline Core::Result<CapturePixels> CaptureToRgba8(VkFormat format, std::span<const uint8_t> texels, uint32_t width,
                                                                uint32_t height)
{
    const uint32_t bytes = CaptureTexelBytes(format);
    if (bytes == 0u)
        return Core::Error{Core::ErrorCode::NotSupported,
                           std::string(Core::NameOf(format)) + " cannot be captured: the formats captured are R8G8B8A8_UNORM "
                           "and _SRGB, B8G8R8A8_UNORM and _SRGB, R16G16B16A16_SFLOAT, R32G32B32A32_SFLOAT, R32_SFLOAT, "
                           "D16_UNORM, D32_SFLOAT, D24_UNORM_S8_UINT, X8_D24_UNORM_PACK32 and D32_SFLOAT_S8_UINT"};
    const size_t count = size_t{width} * height;
    if (texels.size() != count * bytes)
        return Core::Error{Core::ErrorCode::InvalidArgument,
                           "a capture of " + std::to_string(width) + " x " + std::to_string(height) + " texels of " +
                           std::string(Core::NameOf(format)) + " needs " + std::to_string(count * bytes) + " bytes, not " +
                           std::to_string(texels.size())};
    CapturePixels out;
    out.rgba.resize(count * 4u);
    const uint8_t* in = texels.data();
    auto word = [&](size_t i, size_t size) { uint32_t w = 0u; std::memcpy(&w, in + i, size); return w; };
    auto real = [&](size_t i) { float f = 0.f; std::memcpy(&f, in + i, 4u); return f; };
    if (IsCapturedAsDepth(format))
    {
        std::vector<float> depth(count);
        for (size_t t = 0; t < count; ++t)
        {
            if (format == VK_FORMAT_D16_UNORM) depth[t] = static_cast<float>(word(t * 2u, 2u)) / 65535.f;
            else if (format == VK_FORMAT_D24_UNORM_S8_UINT || format == VK_FORMAT_X8_D24_UNORM_PACK32)
                depth[t] = static_cast<float>(word(t * 4u, 4u) & 0x00ffffffu) / 16777215.f;   // the top 8 bits are undefined
            else depth[t] = real(t * 4u);
        }
        out.depth = true;
        out.nearest = count == 0u ? 0.f : *std::min_element(depth.begin(), depth.end());
        out.farthest = count == 0u ? 0.f : *std::max_element(depth.begin(), depth.end());
        const float range = out.farthest - out.nearest;
        for (size_t t = 0; t < count; ++t)
        {
            const uint8_t grey = UnitToByte(range > 0.f ? (depth[t] - out.nearest) / range : depth[t]);
            out.rgba[t * 4u] = out.rgba[t * 4u + 1u] = out.rgba[t * 4u + 2u] = grey;
            out.rgba[t * 4u + 3u] = 255u;
        }
        return out;
    }
    for (size_t t = 0; t < count; ++t)
    {
        uint8_t* px = out.rgba.data() + t * 4u;
        switch (format)
        {
            case VK_FORMAT_B8G8R8A8_UNORM: case VK_FORMAT_B8G8R8A8_SRGB:
                px[0] = in[t * 4u + 2u]; px[1] = in[t * 4u + 1u]; px[2] = in[t * 4u]; px[3] = in[t * 4u + 3u]; break;
            case VK_FORMAT_R16G16B16A16_SFLOAT:
                for (size_t c = 0; c < 3u; ++c) px[c] = UnitToByte(HalfToFloat(static_cast<uint16_t>(word(t * 8u + c * 2u, 2u))));
                px[3] = 255u; break;
            case VK_FORMAT_R32G32B32A32_SFLOAT:
                for (size_t c = 0; c < 3u; ++c) px[c] = UnitToByte(real(t * 16u + c * 4u));
                px[3] = 255u; break;
            case VK_FORMAT_R32_SFLOAT:
                px[0] = px[1] = px[2] = UnitToByte(real(t * 4u)); px[3] = 255u; break;
            default:   // R8G8B8A8_UNORM, _SRGB
                std::memcpy(px, in + t * 4u, 4u); break;
        }
    }
    return out;
}

/**
 * @brief   Writes @p request's image to @p file: one ImmediateSubmit on @p pool that moves the image from its layout to
 *          TRANSFER_SRC_OPTIMAL (unless it is there), copies mip level 0, layer 0 (the depth aspect of a depth format)
 *          into a host-readable buffer made for it, moves it back, and makes the copy visible to the host; then
 *          CaptureToRgba8 and Common::WritePng. Given.
 * @details Call it only once the GPU has finished every command that used the image: Lesson 37's runner calls it after
 *          the captured frame's fence.
 * @par What must hold
 * Refused, each logged once here (category "Capture"), before anything is made or recorded: a null image; a 0 extent;
 * an image without TRANSFER_SRC usage (VUID-vkCmdCopyImageToBuffer-srcImage-00186) or with more than one sample
 * (-srcImage-07973: capture a multisampled image's resolve target instead), checked here because without the
 * validation layer such a copy runs and writes undefined texels; UNDEFINED or PREINITIALIZED as the layout (what the
 * frame left there is not known, or not yet written); each InvalidArgument. A format CaptureToRgba8 does not read:
 * NotSupported. A failed buffer, submit or Invalidate comes back as it is, logged
 * where it was found. A file that cannot be written: FileNotFound, logged here.
 * @par What to log
 * One Info line: "Captured 'shadow map' (VK_FORMAT_D32_SFLOAT, depth 0.25 to 1) to <file>".
 */
[[nodiscard]] inline Core::Result<void> CaptureImage(const Devices::Device& device, GpuMemory::MemoryAllocator& allocator,
                                                     Commands::CommandPool& pool, const CaptureRequest& request,
                                                     const std::filesystem::path& file)
{
    constexpr Core::LogCategoryName kCategory{"Capture"};
    auto refuse = [&](Core::ErrorCode code, std::string why) {
        Core::Error e{code, "the capture '" + request.name + "': " + std::move(why)};
        Core::LogError() << kCategory << e << Core::End();
        return e;
    };
    if (request.image == VK_NULL_HANDLE) return refuse(Core::ErrorCode::InvalidArgument, "the image is null");
    if (request.extent.width == 0u || request.extent.height == 0u) return refuse(Core::ErrorCode::InvalidArgument, "the extent is 0");
    if ((request.usage & VK_IMAGE_USAGE_TRANSFER_SRC_BIT) == 0u)
        return refuse(Core::ErrorCode::InvalidArgument, "the image was made without TRANSFER_SRC usage, which a copy out "
                                                        "needs (VUID-vkCmdCopyImageToBuffer-srcImage-00186): add "
                                                        "VK_IMAGE_USAGE_TRANSFER_SRC_BIT where it is made");
    if (request.samples != VK_SAMPLE_COUNT_1_BIT)
        return refuse(Core::ErrorCode::InvalidArgument, "the image has " + std::to_string(static_cast<uint32_t>(request.samples)) +
                                                        " samples, and a copy needs 1 (VUID-vkCmdCopyImageToBuffer-srcImage-07973): "
                                                        "capture the image it resolves into");
    if (request.layout == VK_IMAGE_LAYOUT_UNDEFINED || request.layout == VK_IMAGE_LAYOUT_PREINITIALIZED)
        return refuse(Core::ErrorCode::InvalidArgument, "its layout is " + std::string(Core::NameOf(request.layout)) +
                                                         ": give the layout the frame left the image in");
    const uint32_t bytes = CaptureTexelBytes(request.format);
    if (bytes == 0u)
        return refuse(Core::ErrorCode::NotSupported, CaptureToRgba8(request.format, {}, 0u, 0u).GetError().Detail());
    const VkExtent2D e = request.extent;
    const VkDeviceSize size = VkDeviceSize{e.width} * e.height * bytes;
    auto buffer = Resources::BufferBuilder()
                      .SetSize(size)
                      .AddUsage(VK_BUFFER_USAGE_TRANSFER_DST_BIT)
                      .SetMemory(GpuMemory::MemoryUsage::HostCached)
                      .SetDebugName("capture " + request.name)
                      .Build(device, allocator);
    if (!buffer) return buffer.GetError();
    const bool depth = IsCapturedAsDepth(request.format);
    const VkImageAspectFlags copied = depth ? VK_IMAGE_ASPECT_DEPTH_BIT : VK_IMAGE_ASPECT_COLOR_BIT;
    const VkImageAspectFlags moved = depth ? Resources::AspectFromFormat(request.format)   // both aspects, with stencil
                                           : VkImageAspectFlags{VK_IMAGE_ASPECT_COLOR_BIT};
    const bool move = request.layout != VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
    auto ran = Commands::ImmediateSubmit(device, pool, [&](VkCommandBuffer cb) {
        if (move) Resources::TransitionImage(cb, request.image, moved, request.layout, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
        VkBufferImageCopy region{};
        region.imageSubresource = {copied, 0u, 0u, 1u};
        region.imageExtent = {e.width, e.height, 1u};
        vkCmdCopyImageToBuffer(cb, request.image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, buffer->Handle(), 1u, &region);
        if (move) Resources::TransitionImage(cb, request.image, moved, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, request.layout);
        Resources::RecordHostReadBarrier(cb, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
    });
    if (!ran) return ran.GetError();
    if (auto fresh = buffer->Invalidate(); !fresh) return fresh.GetError();
    const auto* mapped = static_cast<const uint8_t*>(buffer->MappedData());
    auto pixels = CaptureToRgba8(request.format, std::span<const uint8_t>(mapped, static_cast<size_t>(size)), e.width, e.height);
    if (!pixels) return refuse(pixels.GetError().Code(), pixels.GetError().Detail());
    if (!Common::WritePng(file, pixels->rgba, e.width, e.height))
        return refuse(Core::ErrorCode::FileNotFound, "it could not be written to " + file.generic_string());
    auto line = Core::LogInfo();
    line << kCategory << "Captured '" << request.name << "' (" << Core::NameOf(request.format);
    if (pixels->depth) line << ", depth " << pixels->nearest << " to " << pixels->farthest;
    line << ") to " << file.generic_string() << Core::End();
    return Core::Ok();
}

/**
 * @brief   The file @p request is written to, @p outputFolder / (name + ".png"), unless it is @p targetFile, the frame's
 *          own capture, compared as Windows compares names, whole path and case ignored. Given.
 * @return  The file; or InvalidArgument, logged once here (category "Capture"), when the request would overwrite the
 *          target's capture. Lesson 37's runner calls it before CaptureImage.
 */
[[nodiscard]] inline Core::Result<std::filesystem::path> CaptureFileFor(const std::filesystem::path& outputFolder,
                                                                        const CaptureRequest& request,
                                                                        const std::filesystem::path& targetFile)
{
    const std::filesystem::path file = outputFolder / (request.name + ".png");
    auto key = [](const std::filesystem::path& p) {
        std::error_code ec;
        const std::filesystem::path whole = std::filesystem::absolute(p, ec);
        return CaptureLowerCase((ec ? p : whole).lexically_normal().generic_string());
    };
    if (key(file) == key(targetFile))
    {
        Core::Error e{Core::ErrorCode::InvalidArgument, "the capture '" + request.name + "' would be written to " +
                                                        file.generic_string() + ", the frame's own capture: choose another name"};
        Core::LogError() << Core::LogCategoryName{"Capture"} << e << Core::End();
        return e;
    }
    return file;
}

} // namespace FRG::Framework
