// Starfinder: a night sky made on the CPU, its brightest star found on the GPU by a parallel max reduction, ringed in
// gold, and the GPU's answer checked against the CPU's own.
#pragma once

#include <Framework/App.hpp>
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Pipelines/Compute.hpp>
#include <Pipelines/Pipeline.hpp>
#include <Resources/Buffer.hpp>
#include <Resources/Image.hpp>

namespace Apps
{

class Starfinder final : public FRG::Framework::App
{
public:
    Starfinder();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;

    /// The key the reduction compares: a pixel's brightness in the top 14 bits, its index (y * width + x) in the low
    /// 18. The largest key is the brightest pixel; between two equally bright, the later one.
    static uint32_t Key(uint32_t brightness, uint32_t index) { return (brightness << 18u) | index; }

private:
    FRG::Core::Result<void> MakeSky();
    FRG::Core::Result<void> MakeBuffers();
    FRG::Core::Result<void> MakeSet();
    FRG::Core::Result<void> MakePipelines();
    FRG::Core::Result<void> Check();

    // Options.
    uint32_t seed_{58u};
    uint32_t stars_{1200u};

    enum class Verdict { NotChecked, Match, Mismatch };

    std::vector<uint32_t> sky_;          ///< brightness of each pixel, 0 to 16383, row after row
    uint32_t              expected_{0u}; ///< the CPU's largest key
    Verdict               verdict_{Verdict::NotChecked};

    std::optional<FRG::Resources::Buffer>                skyBuffer_;
    std::optional<FRG::Resources::Buffer>                result_;
    std::optional<FRG::Resources::Image>                 picture_;
    std::optional<FRG::Descriptors::DescriptorSetLayout> setLayout_;
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    VkDescriptorSet                                      set_{VK_NULL_HANDLE};
    std::optional<FRG::Pipelines::Pipeline>              brightest_;
    std::optional<FRG::Pipelines::Pipeline>              paint_;
    FRG::Pipelines::DispatchSize                         groups_{};
};

} // namespace Apps
