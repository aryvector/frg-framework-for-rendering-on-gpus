//@@ step 11
// Starfield: a sky of stars made by one compute pass, sampled and blurred through shared-memory tiles by a second.
#pragma once

#include <Framework/App.hpp>
//@@ step 13
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Pipelines/Compute.hpp>
#include <Pipelines/Pipeline.hpp>
#include <Resources/Image.hpp>
//@@ step 15
#include <Resources/Sampler.hpp>
//@@ step 11

namespace Apps
{

class Starfield final : public FRG::Framework::App
{
public:
    Starfield();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;
//@@ step 13

    /// What both shaders read as push constants, laid out as their push_constant block: 12 bytes.
    struct Settings final
    {
        uint32_t seed;    ///< which random stars the sky has
        uint32_t stars;   ///< stars in a thousand texels
        float    glow;    ///< how strongly the blurred sky is added
    };

private:
    FRG::Core::Result<void> MakeSky();
    FRG::Core::Result<void> MakeSkyPass();
//@@ step 15
    FRG::Core::Result<void> MakePicture();
    FRG::Core::Result<void> MakeGlowPass();
//@@ step 13

    // Options.
    uint32_t seed_{57u};
    uint32_t stars_{12u};
    float    glow_{4.f};

    std::optional<FRG::Resources::Image>                 sky_;        ///< 128 x 128: the stars, one texel each
//@@ step 15
    std::optional<FRG::Resources::Image>                 picture_;    ///< the target's size: what the glow pass writes
    std::optional<FRG::Resources::Sampler>               sampler_;
//@@ step 13
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    std::optional<FRG::Descriptors::DescriptorSetLayout> skyLayout_;
    VkDescriptorSet                                      skySet_{VK_NULL_HANDLE};
    std::optional<FRG::Pipelines::Pipeline>              skyPipeline_;
    FRG::Pipelines::DispatchSize                         skyGroups_{};
//@@ step 15
    std::optional<FRG::Descriptors::DescriptorSetLayout> glowLayout_;
    VkDescriptorSet                                      glowSet_{VK_NULL_HANDLE};
    std::optional<FRG::Pipelines::Pipeline>              glowPipeline_;
    FRG::Pipelines::DispatchSize                         glowGroups_{};
//@@ step 11
};

} // namespace Apps
//@@ end
