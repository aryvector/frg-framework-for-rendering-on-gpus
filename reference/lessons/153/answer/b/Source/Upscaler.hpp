//@@ step 12
// Upscaler: a tiny neural network makes a picture four times larger: each low-resolution pixel's 4 x 4 neighbourhood
// in, its 4 x 4 block out, through 16 hidden units. Two matrix products a row of 64 pixels, the hidden layer kept in
// shared memory between them; then each row's error against the truth, added up by a tree in shared memory.
#pragma once

#include <Framework/App.hpp>
//@@ step 14
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Pipelines/Compute.hpp>
#include <Pipelines/Pipeline.hpp>
//@@ step 13
#include <Resources/Buffer.hpp>
//@@ step 15
#include <Resources/Image.hpp>
//@@ step 12

namespace Apps
{

class Upscaler final : public FRG::Framework::App
{
public:
    Upscaler();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;
//@@ step 13

private:
//@@ step 17
    FRG::Core::Result<void> ChoosePath();
//@@ step 13
    FRG::Core::Result<void> MakeData();
//@@ step 14
    FRG::Core::Result<void> MakeUpscale();
//@@ step 15
    FRG::Core::Result<void> MakePicture();
//@@ step 17

    bool real_{false};       ///< the real path: cooperative matrices
    bool emulated_{false};   ///< --emulated: the emulated path even where the real one is offered
//@@ step 13

    std::optional<FRG::Resources::Buffer>                low_;        ///< 64 x 64 floats: the truth, each 4 x 4 averaged
    std::optional<FRG::Resources::Buffer>                truth_;      ///< 256 x 256 floats
    std::optional<FRG::Resources::Buffer>                layer1_;     ///< 16 x 16 halves
    std::optional<FRG::Resources::Buffer>                layer2_;     ///< 16 x 16 halves
    std::optional<FRG::Resources::Buffer>                upscaled_;   ///< 4,096 rows of 16 floats: each pixel's block
    std::optional<FRG::Resources::Buffer>                errors_;     ///< 64 pairs of floats: each row's squared errors
//@@ step 15
    std::optional<FRG::Resources::Image>                 picture_;    ///< 512 x 512: four panels
//@@ step 14
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    std::optional<FRG::Descriptors::DescriptorSetLayout> upscaleLayout_;
    VkDescriptorSet                                      upscaleSet_{VK_NULL_HANDLE};
    std::optional<FRG::Pipelines::Pipeline>              upscale_;
//@@ step 15
    std::optional<FRG::Descriptors::DescriptorSetLayout> showLayout_;
    VkDescriptorSet                                      showSet_{VK_NULL_HANDLE};
    std::optional<FRG::Pipelines::Pipeline>              show_;
//@@ step 12
};

} // namespace Apps
//@@ end
