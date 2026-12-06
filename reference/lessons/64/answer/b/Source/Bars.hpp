//@@ step 15
// Bars: 256 coloured bars sorted by height on the GPU, one workgroup, a radix sort of eight passes, each pass a stable
// split by one bit counted with a ballot. Every pass is drawn as a band, and the sorted result is read back and
// checked against the CPU's own stable sort.
#pragma once

#include <Framework/App.hpp>
//@@ step 16
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Pipelines/Pipeline.hpp>
#include <Resources/Buffer.hpp>
#include <Resources/Image.hpp>
//@@ step 15

namespace Apps
{

class Bars final : public FRG::Framework::App
{
public:
    Bars();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;

private:
//@@ step 20
    enum class Verdict { NotChecked, Match, Mismatch };

//@@ step 15
    FRG::Core::Result<void> CheckSubgroups();
    FRG::Core::Result<void> MakeKeys();
//@@ step 16
    FRG::Core::Result<void> MakeResources();
    FRG::Core::Result<void> MakePipeline();
//@@ step 20
    FRG::Core::Result<void> Check();
//@@ step 15

    // Options.
    uint32_t seed_{64u};

    std::vector<uint32_t> keys_;       ///< the bars' heights, as given
//@@ step 20
    std::vector<uint32_t> expected_;   ///< the CPU's stable sort: key, then the place it came from, for each place
    Verdict               verdict_{Verdict::NotChecked};
//@@ step 16

    std::optional<FRG::Resources::Buffer>                keyBuffer_;
    std::optional<FRG::Resources::Buffer>                sorted_;
    std::optional<FRG::Resources::Image>                 picture_;
    std::optional<FRG::Descriptors::DescriptorSetLayout> setLayout_;
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    VkDescriptorSet                                      set_{VK_NULL_HANDLE};
    std::optional<FRG::Pipelines::Pipeline>              pipeline_;
//@@ step 15
};

} // namespace Apps
//@@ end
