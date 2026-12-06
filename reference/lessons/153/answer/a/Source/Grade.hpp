//@@ step 7
// Grade: a sunset graded four ways at once, as one matrix product: every pixel's 16 colour terms times a 16 x 16
// matrix of four looks. Cooperative matrices where the GPU offers them (the real path), the subgroup's lanes where not.
#pragma once

#include <Framework/App.hpp>
//@@ step 10
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Pipelines/Compute.hpp>
#include <Pipelines/Pipeline.hpp>
//@@ step 9
#include <Resources/Buffer.hpp>
//@@ step 11
#include <Resources/Image.hpp>
//@@ step 7

namespace Apps
{

class Grade final : public FRG::Framework::App
{
public:
    Grade();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;
//@@ step 8

private:
    FRG::Core::Result<void> ChoosePath();
//@@ step 9
    FRG::Core::Result<void> MakeMatrices();
//@@ step 10
    FRG::Core::Result<void> AskSubgroups();
    FRG::Core::Result<void> MakeMultiply();
//@@ step 11
    FRG::Core::Result<void> MakePicture();
//@@ step 8

    bool     real_{false};          ///< the real path: cooperative matrices
    bool     emulated_{false};      ///< --emulated: the emulated path even where the real one is offered
//@@ step 10
    uint32_t maxSubgroupSize_{0u};  ///< the widest subgroup the GPU may run
//@@ step 9

    std::optional<FRG::Resources::Buffer>                features_;   ///< A: 65,536 rows of 16 halves
    std::optional<FRG::Resources::Buffer>                looks_;      ///< B: 16 x 16 halves
    std::optional<FRG::Resources::Buffer>                graded_;     ///< C: 65,536 rows of 16 floats
//@@ step 11
    std::optional<FRG::Resources::Image>                 picture_;    ///< 512 x 512: the four looks
//@@ step 10
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    std::optional<FRG::Descriptors::DescriptorSetLayout> multiplyLayout_;
    VkDescriptorSet                                      multiplySet_{VK_NULL_HANDLE};
    std::optional<FRG::Pipelines::Pipeline>              multiply_;
    uint32_t                                             multiplyGroups_{0u};
//@@ step 11
    std::optional<FRG::Descriptors::DescriptorSetLayout> showLayout_;
    VkDescriptorSet                                      showSet_{VK_NULL_HANDLE};
    std::optional<FRG::Pipelines::Pipeline>              show_;
//@@ step 7
};

} // namespace Apps
//@@ end
