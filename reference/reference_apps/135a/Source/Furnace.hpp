// Furnace: a banded ball path traced twice by ray queries from a compute shader. On the left it sits in a furnace, a
// closed room whose every surface gives off the same light and whose walls reflect all they receive: there a white
// band, which reflects all it receives too, vanishes, and only the grey band and the grain of the uniform band show.
// On the right the same ball hangs in a sky. A strip under the furnace is painted with FurnaceRadiance, the CPU's
// answer.
#pragma once

#include <Framework/App.hpp>
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Pipelines/Compute.hpp>
#include <Pipelines/Pipeline.hpp>
#include <RayTracing/AsBuild.hpp>
#include <Resources/Image.hpp>

namespace Apps
{

class Furnace final : public FRG::Framework::App
{
public:
    Furnace();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;

    /// The shader's push constants: 24 bytes.
    struct Push final
    {
        float    furnace[4];   ///< FurnaceRadiance of the furnace's light and white walls, rgb, and 1
        uint32_t maxBounces;   ///< bounces after the camera's ray
        uint32_t samples;      ///< paths a pixel
    };

private:
    FRG::Core::Result<void> BuildScene();
    FRG::Core::Result<void> MakePicture();
    FRG::Core::Result<void> MakePipeline();

    uint32_t samples_{64u};
    uint32_t maxBounces_{4u};

    std::optional<FRG::RayTracing::AccelerationStructure> sphere_, scene_;
    std::optional<FRG::Resources::Image>                  picture_;

    std::optional<FRG::Descriptors::DescriptorSetLayout> setLayout_;
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    VkDescriptorSet                                      set_{VK_NULL_HANDLE};
    std::optional<FRG::Pipelines::Pipeline>              trace_;
    FRG::Pipelines::DispatchSize                         groups_{};
    Push                                                 push_{};
};

} // namespace Apps
