// Ribbons: a stacked ribbon chart. Each column's 64 bar heights become running totals on the GPU, a prefix sum built
// from subgroup operations; the totals are the ribbons' edges, drawn as triangles through an index buffer.
#pragma once

#include <Framework/App.hpp>
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Pipelines/Pipeline.hpp>
#include <Resources/Buffer.hpp>

namespace Apps
{

class Ribbons final : public FRG::Framework::App
{
public:
    Ribbons();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;

private:
    FRG::Core::Result<void> CheckSubgroups();
    FRG::Core::Result<void> MakeHeights();
    FRG::Core::Result<void> MakeGeometry();
    FRG::Core::Result<void> MakeSet();
    FRG::Core::Result<void> MakePipelines();

    // Options.
    uint32_t seed_{58u};

    std::vector<uint32_t> heights_;   ///< 64 bands a column, column after column
    std::vector<uint16_t> indices_;   ///< six a quad: two triangles, each starting on the quad's lower edge

    std::optional<FRG::Resources::Buffer>                heightBuffer_;
    std::optional<FRG::Resources::Buffer>                vertices_;
    std::optional<FRG::Resources::Buffer>                indexBuffer_;
    std::optional<FRG::Descriptors::DescriptorSetLayout> setLayout_;
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    VkDescriptorSet                                      set_{VK_NULL_HANDLE};
    std::optional<FRG::Pipelines::Pipeline>              scan_;
    std::optional<FRG::Pipelines::Pipeline>              draw_;
};

} // namespace Apps
