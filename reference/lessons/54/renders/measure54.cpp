// Lesson 54's measurement: the size and the run time of the CPU sweep its tests make, over the correct PlanUpload.
// Built with cl and run by make.py; it needs the reference engine, so it is not in your copy.
#include "PlanUpload.hpp"
#include <Formats/Compressed.hpp>
#include <Formats/FormatTable.hpp>
#include <Formats/FormatSupport.hpp>
#include <Resources/ImageView.hpp>
#include <Core/VkNames.hpp>

#include <cstdio>
#ifdef _WIN32
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif
#include <ctime>
#include <string>
#ifdef _MSC_VER
#define BUILT "cl /O1"
#else
#define BUILT "g++ -O1"
#endif

using namespace FRG::Core;
using namespace FRG::Resources;
using namespace FRG::Formats;
using namespace Subject;      // PlanUpload and UploadPlan (subject/)

// This process's CPU time so far, user and kernel, in seconds (GetProcessTimes counts in 100 ns units). MSVC's
// std::clock gives the wall-clock time since the process started, so it is not used.
static double CpuSeconds()
{
#ifndef _WIN32
    return double(std::clock()) / CLOCKS_PER_SEC;   // the CPU time, here
#else
    FILETIME created, exited, kernel, user;
    GetProcessTimes(GetCurrentProcess(), &created, &exited, &kernel, &user);
    auto ticks = [](FILETIME t) { return (ULONGLONG(t.dwHighDateTime) << 32) | t.dwLowDateTime; };
    return double(ticks(kernel) + ticks(user)) / 1e7;
#endif
}

int main()
{
    static const VkExtent2D sizes[] = {{1u, 1u}, {3u, 5u}, {4u, 4u}, {13u, 7u}, {64u, 1u}, {1u, 64u}, {256u, 4u}, {256u, 256u}};
    size_t formats = 0u, images = 0u, regions = 0u, problems = 0u;
    const double start = CpuSeconds();   // the CPU time of this process, not the wall clock: other work on the
                                         // machine does not count
    for (const FormatInfo& f : AllFormats())
    {
        bool depth = false, stencil = false;
        for (uint32_t i = 0; i < f.componentCount; ++i)
        {
            depth = depth || f.components[i].name == 'D';
            stencil = stencil || f.components[i].name == 'S';
        }
        if (depth && stencil) continue;
        ++formats;
        for (VkExtent2D size : sizes)
            for (uint32_t layers : {1u, 6u})
                for (bool full : {false, true})
                {
                    ImageDesc d;
                    d.format = f.format;
                    d.extent = size;
                    d.arrayLayers = layers;
                    d.mipLevels = full ? MipLevelCount(size) : 1u;
                    d.aspect = AspectFromFormat(f.format);
                    Result<UploadPlan> plan = PlanUpload(d);
                    if (!plan) { ++problems; continue; }
                    for (const VkBufferImageCopy& r : plan->regions) problems += CopyRegionProblems(d, r).size();
                    regions += plan->regions.size();
                    ++images;
                }
    }
    const double seconds = CpuSeconds() - start;
    std::printf("the sweep: %zu formats, %zu images, %zu regions, %zu problems\n", formats, images, regions, problems);
    if (seconds < 0.05) std::printf("planned and checked once, built with " BUILT ": under 0.05 s of CPU time\n");
    else std::printf("planned and checked once, built with " BUILT ": %.3f s of CPU time\n", seconds);

    // Step 11's sample: which of the eleven formats this GPU can make, 13 x 7, the whole chain, 2 layers. Asked only:
    // the test makes and copies them.
    VkApplicationInfo app{VK_STRUCTURE_TYPE_APPLICATION_INFO};
    app.apiVersion = VK_API_VERSION_1_3;
    VkInstanceCreateInfo ici{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
    ici.pApplicationInfo = &app;
    VkInstance instance = VK_NULL_HANDLE;
    if (vkCreateInstance(&ici, nullptr, &instance) != VK_SUCCESS) return 1;
    uint32_t count = 1u;
    VkPhysicalDevice physical = VK_NULL_HANDLE;
    vkEnumeratePhysicalDevices(instance, &count, &physical);
    VkPhysicalDeviceProperties props;
    vkGetPhysicalDeviceProperties(physical, &props);
    std::printf("the sample on %s:\n", props.deviceName);
    size_t made = 0u;   // the formats CheckImageSupport accepts
    for (VkFormat format : {VK_FORMAT_R8_UNORM, VK_FORMAT_R8G8_UNORM, VK_FORMAT_R8G8B8_UNORM, VK_FORMAT_R8G8B8A8_UNORM,
                            VK_FORMAT_R16G16B16A16_UNORM, VK_FORMAT_R32G32B32_SFLOAT, VK_FORMAT_R32G32B32A32_UINT,
                            VK_FORMAT_BC1_RGB_UNORM_BLOCK, VK_FORMAT_BC7_UNORM_BLOCK, VK_FORMAT_D16_UNORM, VK_FORMAT_S8_UINT})
    {
        ImageDesc d;
        d.format = format;
        d.extent = {13u, 7u};
        d.arrayLayers = 2u;
        d.mipLevels = MipLevelCount(d.extent);
        d.usage = VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
        d.aspect = AspectFromFormat(format);
        const bool ok = bool(CheckImageSupport(physical, d));
        made += ok ? 1u : 0u;
        std::printf("  %-34s %s\n", std::string(NameOf(format)).c_str(), ok ? "can be made" : "left out: CheckImageSupport refuses it");
    }
    std::printf("%zu of 11 can be made\n", made);

    // Step 9's figure: where each level of one D16_UNORM image starts and ends in the buffer.
    {
        ImageDesc d;
        d.format = VK_FORMAT_D16_UNORM;
        d.extent = {13u, 7u};
        d.mipLevels = MipLevelCount(d.extent);
        d.aspect = AspectFromFormat(d.format);
        const FormatInfo& f = *FindFormat(d.format);
        Result<UploadPlan> plan = PlanUpload(d);
        if (!plan) return 1;
        std::printf("D16_UNORM 13 x 7, 1 layer, the whole chain:\n");
        for (const VkBufferImageCopy& r : plan->regions)
        {
            const VkDeviceSize bytes = LevelBytes(f, r.imageExtent);
            std::printf("  level %u, %u x %u: bytes %llu to %llu\n", r.imageSubresource.mipLevel, r.imageExtent.width, r.imageExtent.height,
                        (unsigned long long)r.bufferOffset, (unsigned long long)(r.bufferOffset + bytes));
        }
        std::printf("  totalBytes %llu, ImageBytes %llu\n", (unsigned long long)plan->totalBytes, (unsigned long long)*ImageBytes(d));
    }
    vkDestroyInstance(instance, nullptr);
    return 0;
}
