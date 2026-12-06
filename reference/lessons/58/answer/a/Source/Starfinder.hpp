//@@ step 9
// Starfinder: a night sky made on the CPU, its brightest star found on the GPU by a parallel max reduction, ringed in
// gold, and the GPU's answer checked against the CPU's own.
#pragma once

#include <Framework/App.hpp>
//@@ step 14
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Pipelines/Compute.hpp>
#include <Pipelines/Pipeline.hpp>
//@@ step 11
#include <Resources/Buffer.hpp>
#include <Resources/Image.hpp>
//@@ step 9

namespace Apps
{

class Starfinder final : public FRG::Framework::App
{
public:
    Starfinder();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;
//@@ step 10

    /// The key the reduction compares: a pixel's brightness in the top 14 bits, its index (y * width + x) in the low
    /// 18. The largest key is the brightest pixel; between two equally bright, the later one.
    static uint32_t Key(uint32_t brightness, uint32_t index) { return (brightness << 18u) | index; }

private:
    FRG::Core::Result<void> MakeSky();
//@@ step 11
    FRG::Core::Result<void> MakeBuffers();
//@@ step 14
    FRG::Core::Result<void> MakeSet();
    FRG::Core::Result<void> MakePipelines();
//@@ step 16
    FRG::Core::Result<void> Check();
//@@ step 10

    // Options.
    uint32_t seed_{58u};
    uint32_t stars_{1200u};
//@@ step 16

    enum class Verdict { NotChecked, Match, Mismatch };
//@@ step 10

    std::vector<uint32_t> sky_;          ///< brightness of each pixel, 0 to 16383, row after row
    uint32_t              expected_{0u}; ///< the CPU's largest key
//@@ step 16
    Verdict               verdict_{Verdict::NotChecked};
//@@ step 11

    std::optional<FRG::Resources::Buffer>                skyBuffer_;
    std::optional<FRG::Resources::Buffer>                result_;
    std::optional<FRG::Resources::Image>                 picture_;
//@@ step 14
    std::optional<FRG::Descriptors::DescriptorSetLayout> setLayout_;
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    VkDescriptorSet                                      set_{VK_NULL_HANDLE};
//@@ step 15
    std::optional<FRG::Pipelines::Pipeline>              brightest_;
//@@ step 14
    std::optional<FRG::Pipelines::Pipeline>              paint_;
    FRG::Pipelines::DispatchSize                         groups_{};
//@@ step 9
};

} // namespace Apps
//@@ end
