//@@ step 8
// Postcard: a Mandelbrot postcard, written by a compute shader into a storage image and blitted onto the target.
#pragma once

#include <Framework/App.hpp>
//@@ step 11
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Pipelines/Compute.hpp>
#include <Pipelines/Pipeline.hpp>
//@@ step 9
#include <Resources/Buffer.hpp>
#include <Resources/Image.hpp>

#include <glm/glm.hpp>
//@@ step 8

namespace Apps
{

class Postcard final : public FRG::Framework::App
{
public:
    Postcard();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;
//@@ step 9

    /// What the shader reads at set 0, binding 1, laid out as its std430 block: 96 bytes.
    struct View final
    {
        glm::vec2 centre;      ///< the point of the plane at the middle of the picture
        float     scale;       ///< plane units per pixel
        uint32_t  iterations;  ///< the most iterations before a point counts as inside
        glm::vec4 stops[5];    ///< the palette, in linear light, from t = 0 to t = 1
    };

private:
    FRG::Core::Result<void> MakeCard();
    FRG::Core::Result<void> MakeView();
//@@ step 11
    FRG::Core::Result<void> MakeSet();
    FRG::Core::Result<void> MakePipeline();
//@@ step 9

    // Options.
    float    centreX_{-0.6f};
    float    centreY_{0.f};
    float    zoom_{1.f};
    uint32_t iterations_{200u};

    std::optional<FRG::Resources::Image>                card_;
    std::optional<FRG::Resources::Buffer>               view_;
//@@ step 11
    std::optional<FRG::Descriptors::DescriptorSetLayout> setLayout_;
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    VkDescriptorSet                                      set_{VK_NULL_HANDLE};
    std::optional<FRG::Pipelines::Pipeline>              pipeline_;
    FRG::Pipelines::DispatchSize                         groups_{};
//@@ step 8
};

} // namespace Apps
//@@ end
