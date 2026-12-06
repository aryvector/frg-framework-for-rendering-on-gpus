//@@ step 17
// Ribbons: a stacked ribbon chart. Each column's 64 bar heights become running totals on the GPU, a prefix sum built
// from subgroup operations; the totals are the ribbons' edges, drawn as triangles through an index buffer.
#pragma once

#include <Framework/App.hpp>
//@@ step 21
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Pipelines/Pipeline.hpp>
//@@ step 18
#include <Resources/Buffer.hpp>
//@@ step 17

namespace Apps
{

class Ribbons final : public FRG::Framework::App
{
public:
    Ribbons();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;
//@@ step 18

private:
    FRG::Core::Result<void> CheckSubgroups();
    FRG::Core::Result<void> MakeHeights();
//@@ step 19
    FRG::Core::Result<void> MakeGeometry();
//@@ step 21
    FRG::Core::Result<void> MakeSet();
    FRG::Core::Result<void> MakePipelines();
//@@ step 18

    // Options.
    uint32_t seed_{58u};

    std::vector<uint32_t> heights_;   ///< 64 bands a column, column after column
//@@ step 19
    std::vector<uint16_t> indices_;   ///< six a quad: two triangles, each starting on the quad's lower edge
//@@ step 18

    std::optional<FRG::Resources::Buffer>                heightBuffer_;
//@@ step 19
    std::optional<FRG::Resources::Buffer>                vertices_;
    std::optional<FRG::Resources::Buffer>                indexBuffer_;
//@@ step 21
    std::optional<FRG::Descriptors::DescriptorSetLayout> setLayout_;
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    VkDescriptorSet                                      set_{VK_NULL_HANDLE};
    std::optional<FRG::Pipelines::Pipeline>              scan_;
//@@ step 23
    std::optional<FRG::Pipelines::Pipeline>              draw_;
//@@ step 17
};

} // namespace Apps
//@@ end
