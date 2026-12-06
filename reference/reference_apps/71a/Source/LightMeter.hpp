// LightMeter: a harbour at dusk, exposed by a light meter that sums the whole picture in a tree. --mistake leaves out
// one barrier on purpose, and the run must show the race.
#pragma once

#include <Framework/App.hpp>
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Pipelines/Pipeline.hpp>
#include <Resources/Buffer.hpp>
#include <Resources/Image.hpp>

namespace Apps
{

class LightMeter final : public FRG::Framework::App
{
public:
    LightMeter();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;

    /// The one barrier --mistake leaves out, or none.
    enum class Mistake
    {
        None,    ///< every barrier in place
        Scene,   ///< the scene's dispatch to the meter's first level
        Tiles,   ///< the meter's first level to its second
        Mean,    ///< the meter's second level to the exposure
        Tree,    ///< the barrier at the end of each round of the meter's tree, in the shader
    };

private:
    FRG::Core::Result<void> MakeImages();
    FRG::Core::Result<void> MakeBuffers();
    FRG::Core::Result<void> MakeSet();
    FRG::Core::Result<void> MakePipelines();

    Mistake mistake_{Mistake::None};

    std::optional<FRG::Resources::Image>                 hdr_;
    std::optional<FRG::Resources::Image>                 picture_;
    std::optional<FRG::Resources::Buffer>                tiles_;
    std::optional<FRG::Resources::Buffer>                mean_;
    std::optional<FRG::Descriptors::DescriptorSetLayout> setLayout_;
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    VkDescriptorSet                                      set_{VK_NULL_HANDLE};
    std::optional<FRG::Pipelines::Pipeline>              scene_;
    std::optional<FRG::Pipelines::Pipeline>              meter_;
    std::optional<FRG::Pipelines::Pipeline>              expose_;
};

} // namespace Apps
