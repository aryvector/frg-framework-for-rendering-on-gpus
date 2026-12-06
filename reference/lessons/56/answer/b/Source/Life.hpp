//@@ step 14
// Life: Conway's Game of Life on a torus, one generation a frame, the GPU's result checked against a CPU run.
#pragma once

#include <Framework/App.hpp>
//@@ step 18
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Pipelines/Compute.hpp>
#include <Pipelines/Pipeline.hpp>
//@@ step 19
#include <Presentation/FrameRing.hpp>
//@@ step 15
#include <Resources/Image.hpp>
#include <Resources/ImageView.hpp>
//@@ step 14

namespace Apps
{

class Life final : public FRG::Framework::App
{
public:
    Life();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;
//@@ step 16

    /// One generation on the CPU: each cell's age (0: dead), row after row. The reference the GPU is checked against.
    static std::vector<uint32_t> Step(const std::vector<uint32_t>& now, uint32_t size);
//@@ step 14

private:
//@@ step 20
    enum class Verdict { NotChecked, Match, Mismatch };

//@@ step 15
    FRG::Core::Result<void> MakeImages();
//@@ step 16
    FRG::Core::Result<void> MakeSeed();
//@@ step 18
    FRG::Core::Result<void> MakeSets();
    FRG::Core::Result<void> MakePipeline();
//@@ step 20
    FRG::Core::Result<void> Check();
//@@ step 16

    // Options.
    uint32_t generations_{64u};
    uint32_t seed_{56u};
    uint32_t density_{30u};

    std::vector<uint32_t> start_;      ///< generation 0
    std::vector<uint32_t> expected_;   ///< generation `generations_`, from the CPU
//@@ step 20
    Verdict               verdict_{Verdict::NotChecked};
//@@ step 15

    FRG::Resources::ImageDesc                             stateDesc_{};
    std::optional<FRG::Resources::Image>                  state_;      ///< two layers: generation k is in layer k % 2
    std::array<std::optional<FRG::Resources::ImageView>, 2> layer_;    ///< a 2D view of each layer
    std::optional<FRG::Resources::Image>                  picture_;    ///< one pixel a cell, enlarged by the blit
//@@ step 18
    std::optional<FRG::Descriptors::DescriptorSetLayout>   setLayout_;
    std::optional<FRG::Descriptors::DescriptorAllocator>   sets_;
    std::array<VkDescriptorSet, 2>                         set_{};     ///< set_[s] reads layer s, writes the other
    std::optional<FRG::Pipelines::Pipeline>                pipeline_;
    FRG::Pipelines::DispatchSize                           groups_{};
//@@ step 19
    FRG::Presentation::FrameRing                           ring_{2u};
//@@ step 14
};

} // namespace Apps
//@@ end
