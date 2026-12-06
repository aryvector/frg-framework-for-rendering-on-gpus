// Lanterns: four rings of 64 lanterns passing values through shared memory, and a detector counting every wrong read.
// --mistake leaves out one barrier() on purpose, and the rings must show the race.
#pragma once

#include <Framework/App.hpp>
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Pipelines/Pipeline.hpp>
#include <Resources/Buffer.hpp>
#include <Resources/Image.hpp>

namespace Apps
{

class Lanterns final : public FRG::Framework::App
{
public:
    Lanterns();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;
    FRG::Core::Result<void> Cleanup() override;

    /// The one barrier() --mistake leaves out of the detector's shader, or none.
    enum class Mistake
    {
        None,       ///< every barrier in place
        Subject,    ///< the subject's: between the publish and the read
        Detector,   ///< the detector's own, at the end of a trial
        Total,      ///< between the subgroups' adds and lane 0's read of the total
    };

private:
    FRG::Core::Result<void> MakeResources();
    FRG::Core::Result<void> MakeSet();
    FRG::Core::Result<void> MakePipelines();

    Mistake mistake_{Mistake::None};

    std::optional<FRG::Resources::Buffer>                record_;
    std::optional<FRG::Resources::Image>                 picture_;
    std::optional<FRG::Descriptors::DescriptorSetLayout> setLayout_;
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    VkDescriptorSet                                      set_{VK_NULL_HANDLE};
    std::optional<FRG::Pipelines::Pipeline>              detector_;
    std::optional<FRG::Pipelines::Pipeline>              rings_;
};

} // namespace Apps
