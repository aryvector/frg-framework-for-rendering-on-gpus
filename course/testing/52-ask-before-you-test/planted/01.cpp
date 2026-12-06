// Lesson 52's planted bug 01. Read it after the judge has named it, not before: your tests are meant to find it.
// It asks the GPU whether it has imageCubeArray, not the device whether it was created with it.
#include "PlanTexture.hpp"

#include <Formats/FormatSupport.hpp>

#include <algorithm>
#include <string>

using namespace FRG::Core;
using namespace FRG::Devices;
using namespace FRG::Resources;
using namespace FRG::Formats;

namespace Subject
{

Result<TexturePlan> PlanTexture(const Device& device, const TextureRequest& request)
{
    if (request.width == 0u || request.height == 0u)
        return Error(ErrorCode::InvalidArgument, "a texture of " + std::to_string(request.width) + " x " + std::to_string(request.height) +
                                                     " has no texels");
    if (request.cubes != 0u && request.width != request.height)
        return Error(ErrorCode::InvalidArgument, "a cube map's faces are square, not " + std::to_string(request.width) + " x " +
                                                     std::to_string(request.height));
    const DeviceFeatures& enabled = device.EnabledFeatures();   // what the device was created with, not what the GPU has
    VkPhysicalDeviceFeatures has{};
    vkGetPhysicalDeviceFeatures(device.PhysicalHandle(), &has);
    if (request.cubes >= 2u && !has.imageCubeArray)
        return Error(ErrorCode::NotSupported, "a cube array needs the imageCubeArray feature, and this device was created without it");
    const VkPhysicalDevice physical = device.PhysicalHandle();

    TexturePlan plan;
    ImageDesc& image = plan.image;
    image.debugName = "texture";
    image.usage = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
    if (request.hdr)
    {
        const VkFormatFeatureFlags2 filtered = VK_FORMAT_FEATURE_2_SAMPLED_IMAGE_BIT | VK_FORMAT_FEATURE_2_SAMPLED_IMAGE_FILTER_LINEAR_BIT;
        const bool r32 = (QueryFormatFeatures(physical, VK_FORMAT_R32G32B32A32_SFLOAT).optimal & filtered) == filtered;
        image.format = r32 ? VK_FORMAT_R32G32B32A32_SFLOAT : VK_FORMAT_R16G16B16A16_SFLOAT;
    }
    else
        image.format = request.srgb ? VK_FORMAT_R8G8B8A8_SRGB : VK_FORMAT_R8G8B8A8_UNORM;
    if (request.cubes == 0u)
        image.viewType = VK_IMAGE_VIEW_TYPE_2D;
    else
    {
        image.flags = VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT;
        image.arrayLayers = 6u * request.cubes;
        image.viewType = request.cubes == 1u ? VK_IMAGE_VIEW_TYPE_CUBE : VK_IMAGE_VIEW_TYPE_CUBE_ARRAY;
    }

    image.extent = {1u, 1u};
    Result<ImageLimits> limits = QueryImageLimits(physical, image);   // the largest image of this kind
    if (!limits) return limits.GetError();
    uint32_t width = request.width, height = request.height;
    while (width > limits->maxExtent.width || height > limits->maxExtent.height)
    {
        width = std::max(1u, width / 2u);   // both together: the shape is kept
        height = std::max(1u, height / 2u);
    }
    image.extent = {width, height};
    image.mipLevels = MipLevelCount(image.extent);   // the chain of the size that fits
    if (image.arrayLayers > limits->maxArrayLayers)
        return Error(ErrorCode::NotSupported, std::to_string(request.cubes) + " cubes are " + std::to_string(image.arrayLayers) +
                                                  " layers, more than this device allows, " + std::to_string(limits->maxArrayLayers));

    plan.anisotropy = enabled.samplerAnisotropy ? std::clamp(request.anisotropy, 1.0f, device.Properties().limits.maxSamplerAnisotropy) : 1.0f;

    if (Result<void> ok = CheckImageSupport(physical, image); !ok) return ok.GetError();
    return plan;
}

} // namespace Subject
