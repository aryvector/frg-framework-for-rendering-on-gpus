//@@ step 14
// SnellsWindow: the view from the bottom of a pool, looking up. The whole sky comes through a circle of the water's
// surface, Snell's window; past its edge the surface is a mirror, total internal reflection, showing the pool. The
// pool and the balls in it are each found by an intersection shader; the paths, lit only by the sky through the
// surface, are ended by Russian roulette.
#pragma once

//@@ step 16
#include <Descriptors/DescriptorSetLayout.hpp>
//@@ step 14
#include <Framework/App.hpp>
//@@ step 16
#include <Pipelines/Pipeline.hpp>
//@@ step 15
#include <RayTracing/AsBuild.hpp>
#include <Resources/Buffer.hpp>
//@@ step 16
#include <Resources/Image.hpp>
//@@ step 14

namespace Apps
{

class SnellsWindow final : public FRG::Framework::App
{
public:
    SnellsWindow();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;
//@@ step 16

    /// The ray generation shader's push constants: 8 bytes.
    struct Push final
    {
        uint32_t samples;   ///< paths a pixel
        uint32_t seed;      ///< mixed into every pixel's random numbers
    };
//@@ step 14

private:
//@@ step 15
    FRG::Core::Result<void> BuildScene();
//@@ step 16
    FRG::Core::Result<void> MakePicture();
    FRG::Core::Result<void> MakeSet();
    FRG::Core::Result<void> MakePipeline();
    FRG::Core::Result<void> MakeTable();
//@@ step 14

    uint32_t samples_{128u};
    uint32_t seed_{143u};
//@@ step 15

    std::optional<FRG::Resources::Buffer>                 balls_;   ///< the balls: centre, radius, colour; read by the shaders
    std::optional<FRG::RayTracing::AccelerationStructure> boxes_;   ///< a bottom level: the pool's box, then a box a ball
    std::optional<FRG::RayTracing::AccelerationStructure> scene_;   ///< the top level: one instance
//@@ step 16

    std::optional<FRG::Resources::Image>                 picture_;
    std::optional<FRG::Descriptors::DescriptorSetLayout> setLayout_;
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    VkDescriptorSet                                      set_{VK_NULL_HANDLE};
    std::optional<FRG::Pipelines::Pipeline>              pipeline_;

    std::optional<FRG::Resources::Buffer> table_;   ///< the shader binding table
    VkStridedDeviceAddressRegionKHR       raygenRegion_{}, missRegion_{}, hitRegion_{}, callableRegion_{};
//@@ step 14
};

} // namespace Apps
