//@@ step 8
// LightMeter: a harbour at dusk, exposed by a light meter that sums the whole picture in a tree. --mistake leaves out
// one barrier on purpose, and the run must show the race.
#pragma once

#include <Framework/App.hpp>
//@@ step 9
#include <Descriptors/DescriptorSetLayout.hpp>
//@@ step 10
#include <Pipelines/Pipeline.hpp>
//@@ step 9
#include <Resources/Buffer.hpp>
#include <Resources/Image.hpp>
//@@ step 8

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
//@@ step 9
    FRG::Core::Result<void> MakeImages();
    FRG::Core::Result<void> MakeBuffers();
    FRG::Core::Result<void> MakeSet();
//@@ step 10
    FRG::Core::Result<void> MakePipelines();
//@@ step 9

//@@ step 8
    Mistake mistake_{Mistake::None};
//@@ step 9

    std::optional<FRG::Resources::Image>                 hdr_;
    std::optional<FRG::Resources::Image>                 picture_;
    std::optional<FRG::Resources::Buffer>                tiles_;
    std::optional<FRG::Resources::Buffer>                mean_;
    std::optional<FRG::Descriptors::DescriptorSetLayout> setLayout_;
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    VkDescriptorSet                                      set_{VK_NULL_HANDLE};
//@@ step 11
    std::optional<FRG::Pipelines::Pipeline>              scene_;
//@@ step 10
    std::optional<FRG::Pipelines::Pipeline>              meter_;
//@@ step 11
    std::optional<FRG::Pipelines::Pipeline>              expose_;
//@@ step 8
};

} // namespace Apps
//@@ end
