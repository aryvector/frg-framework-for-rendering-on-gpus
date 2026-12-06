// Life: Conway's Game of Life on a torus, one generation a frame, the GPU's result checked against a CPU run.
#pragma once

#include <Framework/App.hpp>
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Pipelines/Compute.hpp>
#include <Pipelines/Pipeline.hpp>
#include <Presentation/FrameRing.hpp>
#include <Resources/Image.hpp>
#include <Resources/ImageView.hpp>

namespace Apps
{

class Life final : public FRG::Framework::App
{
public:
    Life();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;

    /// One generation on the CPU: each cell's age (0: dead), row after row. The reference the GPU is checked against.
    static std::vector<uint32_t> Step(const std::vector<uint32_t>& now, uint32_t size);

private:
    enum class Verdict { NotChecked, Match, Mismatch };

    FRG::Core::Result<void> MakeImages();
    FRG::Core::Result<void> MakeSeed();
    FRG::Core::Result<void> MakeSets();
    FRG::Core::Result<void> MakePipeline();
    FRG::Core::Result<void> Check();

    // Options.
    uint32_t generations_{64u};
    uint32_t seed_{56u};
    uint32_t density_{30u};

    std::vector<uint32_t> start_;      ///< generation 0
    std::vector<uint32_t> expected_;   ///< generation `generations_`, from the CPU
    Verdict               verdict_{Verdict::NotChecked};

    FRG::Resources::ImageDesc                             stateDesc_{};
    std::optional<FRG::Resources::Image>                  state_;      ///< two layers: generation k is in layer k % 2
    std::array<std::optional<FRG::Resources::ImageView>, 2> layer_;    ///< a 2D view of each layer
    std::optional<FRG::Resources::Image>                  picture_;    ///< one pixel a cell, enlarged by the blit
    std::optional<FRG::Descriptors::DescriptorSetLayout>   setLayout_;
    std::optional<FRG::Descriptors::DescriptorAllocator>   sets_;
    std::array<VkDescriptorSet, 2>                         set_{};     ///< set_[s] reads layer s, writes the other
    std::optional<FRG::Pipelines::Pipeline>                pipeline_;
    FRG::Pipelines::DispatchSize                           groups_{};
    FRG::Presentation::FrameRing                           ring_{2u};
};

} // namespace Apps
