//@@ step 8
// Furnace: a banded ball path traced twice by ray queries from a compute shader. On the left it sits in a furnace, a
// closed room whose every surface gives off the same light and whose walls reflect all they receive: there a white
// band, which reflects all it receives too, vanishes, and only the grey band and the grain of the uniform band show.
// On the right the same ball hangs in a sky. A strip under the furnace is painted with FurnaceRadiance, the CPU's
// answer.
#pragma once

#include <Framework/App.hpp>
//@@ step 10
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Pipelines/Compute.hpp>
#include <Pipelines/Pipeline.hpp>
//@@ step 9
#include <RayTracing/AsBuild.hpp>
//@@ step 10
#include <Resources/Image.hpp>
//@@ step 8

namespace Apps
{

class Furnace final : public FRG::Framework::App
{
public:
    Furnace();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;
//@@ step 10

    /// The shader's push constants: 24 bytes.
    struct Push final
    {
        float    furnace[4];   ///< FurnaceRadiance of the furnace's light and white walls, rgb, and 1
        uint32_t maxBounces;   ///< bounces after the camera's ray
        uint32_t samples;      ///< paths a pixel
    };
//@@ step 8

private:
//@@ step 9
    FRG::Core::Result<void> BuildScene();
//@@ step 10
    FRG::Core::Result<void> MakePicture();
    FRG::Core::Result<void> MakePipeline();

//@@ step 8
    uint32_t samples_{64u};
    uint32_t maxBounces_{4u};
//@@ step 9

    std::optional<FRG::RayTracing::AccelerationStructure> sphere_, scene_;
//@@ step 10
    std::optional<FRG::Resources::Image>                  picture_;

    std::optional<FRG::Descriptors::DescriptorSetLayout> setLayout_;
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    VkDescriptorSet                                      set_{VK_NULL_HANDLE};
    std::optional<FRG::Pipelines::Pipeline>              trace_;
    FRG::Pipelines::DispatchSize                         groups_{};
    Push                                                 push_{};
//@@ step 8
};

} // namespace Apps
