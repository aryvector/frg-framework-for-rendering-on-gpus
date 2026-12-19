// Picture: a compute shader paints a picture into a storage image, which is then copied (blitted) onto the target.
#pragma once

#include <Framework/App.hpp>
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Pipelines/Compute.hpp>
#include <Pipelines/Pipeline.hpp>
#include <Resources/Image.hpp>

namespace Apps
{

class Picture final : public FRG::Framework::App
{
public:
    Picture();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;

private:
    FRG::Core::Result<void> MakeCanvas();
    FRG::Core::Result<void> MakeSet();
    FRG::Core::Result<void> MakePipeline();

    uint32_t rings_{8u};   // --rings 12: the shader's push constant

    std::optional<FRG::Resources::Image>                 canvas_;
    std::optional<FRG::Descriptors::DescriptorSetLayout> setLayout_;
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    VkDescriptorSet                                      set_{VK_NULL_HANDLE};
    std::optional<FRG::Pipelines::Pipeline>              pipeline_;
};

} // namespace Apps
