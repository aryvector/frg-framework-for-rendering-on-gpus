// SnellsWindow: the view from the bottom of a pool, looking up. The whole sky comes through a circle of the water's
// surface, Snell's window; past its edge the surface is a mirror, total internal reflection, showing the pool. The
// pool and the balls in it are each found by an intersection shader; the paths, lit only by the sky through the
// surface, are ended by Russian roulette.
#pragma once

#include <Descriptors/DescriptorSetLayout.hpp>
#include <Framework/App.hpp>
#include <Pipelines/Pipeline.hpp>
#include <RayTracing/AsBuild.hpp>
#include <Resources/Buffer.hpp>
#include <Resources/Image.hpp>

namespace Apps
{

class SnellsWindow final : public FRG::Framework::App
{
public:
    SnellsWindow();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;

    /// The ray generation shader's push constants: 8 bytes.
    struct Push final
    {
        uint32_t samples;   ///< paths a pixel
        uint32_t seed;      ///< mixed into every pixel's random numbers
    };

private:
    FRG::Core::Result<void> BuildScene();
    FRG::Core::Result<void> MakePicture();
    FRG::Core::Result<void> MakeSet();
    FRG::Core::Result<void> MakePipeline();
    FRG::Core::Result<void> MakeTable();

    uint32_t samples_{128u};
    uint32_t seed_{143u};

    std::optional<FRG::Resources::Buffer>                 balls_;   ///< the balls: centre, radius, colour; read by the shaders
    std::optional<FRG::RayTracing::AccelerationStructure> boxes_;   ///< a bottom level: the pool's box, then a box a ball
    std::optional<FRG::RayTracing::AccelerationStructure> scene_;   ///< the top level: one instance

    std::optional<FRG::Resources::Image>                 picture_;
    std::optional<FRG::Descriptors::DescriptorSetLayout> setLayout_;
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    VkDescriptorSet                                      set_{VK_NULL_HANDLE};
    std::optional<FRG::Pipelines::Pipeline>              pipeline_;

    std::optional<FRG::Resources::Buffer> table_;   ///< the shader binding table
    VkStridedDeviceAddressRegionKHR       raygenRegion_{}, missRegion_{}, hitRegion_{}, callableRegion_{};
};

} // namespace Apps
