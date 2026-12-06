// Copper: a hammered copper ball whose normal is stored four ways in one first pass, and lit from each. Three numbers
// in 16-bit floats, 8 bytes; three in 8 bits, 4 bytes; octahedral in two 8-bit numbers, 2 bytes; octahedral in two
// 16-bit numbers, 4 bytes. Under each ball, the bytes its normal takes and the worst angle the packing turns it by.
#pragma once

#include <Framework/App.hpp>
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Pipelines/Pipeline.hpp>
#include <Resources/Buffer.hpp>
#include <Resources/Image.hpp>
#include <Resources/Sampler.hpp>

#include <glm/glm.hpp>

namespace Apps
{

class Copper final : public FRG::Framework::App
{
public:
    Copper();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;

    /// What the first pass is pushed, for both of its stages: 68 bytes.
    struct Scene final
    {
        glm::mat4 viewProjection;
        float     dimples;   ///< dents around the ball
    };
    /// What the second pass is pushed: 36 bytes. One entry a way, in the panels' order.
    struct Bars final
    {
        std::array<uint32_t, 4> bytes;   ///< the bytes the normal takes
        std::array<float, 4>    worst;   ///< the worst angle the packing turns a normal by, in degrees
        float                   shine;   ///< how sharp the copper's glint is
    };

private:
    FRG::Core::Result<void> MakeBall();
    FRG::Core::Result<void> MakeTargets();
    FRG::Core::Result<void> MakeFirstPass();
    void RecordFirstPass(VkCommandBuffer cb) const;
    FRG::Core::Result<void> MakeSecondPass();
    FRG::Core::Result<void> Measure();

    // Options.
    uint32_t dimples_{28u};          ///< dents around the ball
    float    shine_{300.f};          ///< how sharp the glint is: the sharper, the more a turned normal shows
    uint32_t directions_{100000u};   ///< directions the measurement tries

    std::optional<FRG::Resources::Buffer> vertices_;
    std::optional<FRG::Resources::Buffer> indices_;
    uint32_t                              indexCount_{0u};
    Scene                                 scene_{};

    VkExtent2D                                          extent_{};
    std::optional<FRG::Resources::Image>                albedo_;    ///< the copper, and a 1 where the ball is
    std::array<std::optional<FRG::Resources::Image>, 4> normals_;   ///< the normal, stored four ways
    std::optional<FRG::Pipelines::Pipeline>             pack_;      ///< ball.vert, pack.frag

    // The second pass.
    std::optional<FRG::Resources::Sampler>               sampler_;
    std::optional<FRG::Descriptors::DescriptorSetLayout> setLayout_;   ///< 0: albedo, 1 to 4: the normals
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    VkDescriptorSet                                      set_{VK_NULL_HANDLE};
    std::optional<FRG::Pipelines::Pipeline>              show_;        ///< screen.vert, show.frag
    Bars                                                 bars_{};
};

} // namespace Apps
