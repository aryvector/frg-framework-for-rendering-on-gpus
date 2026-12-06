// Village: a field of houses. A compute pass zones the plots and writes how many houses of each kind there are into
// the indirect commands; one indexed indirect draw per kind of house draws them, instanced; a census shows the counts.
#pragma once

#include <Framework/App.hpp>
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Pipelines/Compute.hpp>
#include <Pipelines/Pipeline.hpp>
#include <Resources/Buffer.hpp>

namespace Apps
{

class Village final : public FRG::Framework::App
{
public:
    Village();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;

private:
    FRG::Core::Result<void> MakeMeshes();
    FRG::Core::Result<void> MakeCommands();
    FRG::Core::Result<void> MakeSet();
    FRG::Core::Result<void> MakeZoning();
    FRG::Core::Result<void> MakeHouses();
    FRG::Core::Result<void> MakeCensus();

    uint32_t seed_{83u};

    std::optional<FRG::Resources::Buffer>                vertices_;   // the three houses' vertices, one after another
    std::optional<FRG::Resources::Buffer>                indices_;    // their strips, 16-bit, cut by the restart index
    std::optional<FRG::Resources::Buffer>                commands_;   // one indexed indirect command a kind
    std::optional<FRG::Resources::Buffer>                plots_;      // each kind's plots, from its firstInstance
    std::optional<FRG::Descriptors::DescriptorSetLayout> setLayout_;
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    VkDescriptorSet                                      set_{VK_NULL_HANDLE};
    std::optional<FRG::Pipelines::Pipeline>              zoning_;     // the compute pipeline
    FRG::Pipelines::DispatchSize                         groups_{};
    std::optional<FRG::Pipelines::Pipeline>              houses_;     // strips, restart, the vertex buffer
    std::optional<FRG::Pipelines::Pipeline>              census_;     // three bars, no vertex buffer
};

} // namespace Apps
