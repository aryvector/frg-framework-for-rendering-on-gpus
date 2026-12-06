//@@ step 8
// Village: a field of houses. A compute pass zones the plots and writes how many houses of each kind there are into
// the indirect commands; one indexed indirect draw per kind of house draws them, instanced; a census shows the counts.
#pragma once

#include <Framework/App.hpp>
//@@ step 10
#include <Descriptors/DescriptorSetLayout.hpp>
//@@ step 12
#include <Pipelines/Compute.hpp>
#include <Pipelines/Pipeline.hpp>
//@@ step 9
#include <Resources/Buffer.hpp>
//@@ step 8

namespace Apps
{

class Village final : public FRG::Framework::App
{
public:
    Village();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;
//@@ step 9

private:
    FRG::Core::Result<void> MakeMeshes();
//@@ step 10
    FRG::Core::Result<void> MakeCommands();
    FRG::Core::Result<void> MakeSet();
//@@ step 12
    FRG::Core::Result<void> MakeZoning();
//@@ step 13
    FRG::Core::Result<void> MakeHouses();
//@@ step 14
    FRG::Core::Result<void> MakeCensus();
//@@ step 12

    uint32_t seed_{83u};
//@@ step 9

    std::optional<FRG::Resources::Buffer>                vertices_;   // the three houses' vertices, one after another
    std::optional<FRG::Resources::Buffer>                indices_;    // their strips, 16-bit, cut by the restart index
//@@ step 10
    std::optional<FRG::Resources::Buffer>                commands_;   // one indexed indirect command a kind
    std::optional<FRG::Resources::Buffer>                plots_;      // each kind's plots, from its firstInstance
    std::optional<FRG::Descriptors::DescriptorSetLayout> setLayout_;
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    VkDescriptorSet                                      set_{VK_NULL_HANDLE};
//@@ step 12
    std::optional<FRG::Pipelines::Pipeline>              zoning_;     // the compute pipeline
    FRG::Pipelines::DispatchSize                         groups_{};
//@@ step 13
    std::optional<FRG::Pipelines::Pipeline>              houses_;     // strips, restart, the vertex buffer
//@@ step 14
    std::optional<FRG::Pipelines::Pipeline>              census_;     // three bars, no vertex buffer
//@@ step 8
};

} // namespace Apps
//@@ end
