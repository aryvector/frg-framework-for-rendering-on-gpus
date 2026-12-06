//@@ step 9
// Sparks: a fountain of falling sparks. Each frame a compute shader moves every spark of the live list, and a
// wave-level compaction (a ballot in each subgroup, one atomic add a subgroup) packs the survivors and the new sparks
// into the other list of a ring of two; the points are then drawn from the list the frame wrote.
#pragma once

#include <Framework/App.hpp>
//@@ step 10
#include <Descriptors/DescriptorSetLayout.hpp>
//@@ step 11
#include <Pipelines/Compute.hpp>
#include <Pipelines/Pipeline.hpp>
//@@ step 10
#include <Presentation/FrameRing.hpp>
#include <Resources/Buffer.hpp>
//@@ step 9

namespace Apps
{

class Sparks final : public FRG::Framework::App
{
public:
    Sparks();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;
//@@ step 10

    /// One spark as the shaders' std430 buffers hold it: 32 bytes.
    struct Spark final
    {
        int32_t  position[2];   ///< in sixteenths of a pixel
        int32_t  velocity[2];   ///< in sixteenths of a pixel a frame
        uint32_t age;           ///< frames since it was made
        uint32_t life;          ///< the frame count it lives; 0 marks a slot nothing wrote
        uint32_t unused[2];
    };
//@@ step 11
    /// What the compute shader is pushed each frame.
    struct Step final
    {
        uint32_t frame;   ///< the frame's index: the new sparks are numbered from frame x kSpawn
        uint32_t seed;
    };
//@@ step 9

private:
    FRG::Core::Result<void> CheckSubgroups();
//@@ step 10
    FRG::Core::Result<void> MakeLists();
    FRG::Core::Result<void> MakeSets();
//@@ step 11
    FRG::Core::Result<void> MakeComputePipeline();
//@@ step 13
    FRG::Core::Result<void> MakeDrawPipeline();
//@@ step 12

    // Options.
    uint32_t seed_{64u};
//@@ step 11

    uint32_t                                             subgroupSize_{0u};
//@@ step 10
    FRG::Presentation::FrameRing                         ring_{2u};
    std::array<std::optional<FRG::Resources::Buffer>, 2> lists_;
    std::optional<FRG::Descriptors::DescriptorSetLayout> setLayout_;
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    std::array<VkDescriptorSet, 2>                       set_{};
//@@ step 11
    std::optional<FRG::Pipelines::Pipeline>              compute_;
//@@ step 13
    std::optional<FRG::Pipelines::Pipeline>              draw_;
//@@ step 11
    FRG::Pipelines::DispatchSize                         groups_{};
//@@ step 9
};

} // namespace Apps
//@@ end
