/**
 * @file    PlanTexture.hpp
 * @brief   Lesson 52's subject: the plan of a texture, fitted to the device it will live on. You write its tests, in
 *          MyTests.cpp; you do not change it.
 * @details Every decision it makes depends on the device, which is why its tests must ask the device first:
 *            * the format: floating-point texels as R32G32B32A32_SFLOAT when the device can filter that format
 *              (SAMPLED_IMAGE_FILTER_LINEAR is not required of it), and R16G16B16A16_SFLOAT otherwise (whose filtering
 *              is required); 8-bit texels as R8G8B8A8_UNORM, or _SRGB;
 *            * the size: halved, width and height together, until it fits the largest image of that kind
 *              (QueryImageLimits, Lesson 50), so the shape is kept; and the full mip chain of the size that fits;
 *            * a cube array: only on a device created with imageCubeArray ENABLED; a device whose GPU has the feature
 *              but was made without it cannot have one;
 *            * anisotropic filtering: only on a device created with samplerAnisotropy enabled, and never more than its
 *              limit, maxSamplerAnisotropy; without the feature, the plan's anisotropy is 1 (none).
 *          The plan is checked with CheckImageSupport (Lesson 50) before it is returned.
 */
#pragma once

#include <Devices/Device.hpp>
#include <Resources/Image.hpp>
#include <Core/Result.hpp>

#include <cstdint>

namespace Subject
{

/// @brief   What a material asks of its texture, before the device has had its say.
struct TextureRequest final
{
    uint32_t width{0u};
    uint32_t height{0u};
    uint32_t cubes{0u};          ///< 0: a 2D texture; 1: a cube map (width == height); 2 or more: a cube array of that many
    bool     hdr{false};         ///< floating-point texels, beyond 0 to 1
    bool     srgb{false};        ///< 8-bit texels that hold sRGB-encoded colour (Lesson 46); ignored when hdr
    float    anisotropy{1.0f};   ///< the anisotropic filtering asked for; 1 is none
};

/// @brief   The texture as the device can have it.
struct TexturePlan final
{
    FRG::Resources::ImageDesc image;              ///< format, extent, mip levels, layers, flags and view type; usage SAMPLED | TRANSFER_DST |
                                                  ///< TRANSFER_SRC (uploaded, and its mips made from level 0)
    float                     anisotropy{1.0f};   ///< for its sampler: 1 to maxSamplerAnisotropy
};

/**
 * @brief   The plan of the texture @p request asks for, on @p device.
 * @return  The plan; InvalidArgument for a size of 0, or a cube map that is not square; NotSupported for a cube array on
 *          a device without imageCubeArray enabled, for more layers than the device allows, or when CheckImageSupport
 *          refuses the plan (its reasons in the message).
 */
[[nodiscard]] FRG::Core::Result<TexturePlan> PlanTexture(const FRG::Devices::Device& device, const TextureRequest& request);

} // namespace Subject
