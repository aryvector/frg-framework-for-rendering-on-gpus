//@@ step 14
// Copper: a hammered copper ball whose normal is stored four ways in one first pass, and lit from each. Three numbers
// in 16-bit floats, 8 bytes; three in 8 bits, 4 bytes; octahedral in two 8-bit numbers, 2 bytes; octahedral in two
// 16-bit numbers, 4 bytes. Under each ball, the bytes its normal takes and the worst angle the packing turns it by.
#pragma once

#include <Framework/App.hpp>
//@@ step 17
#include <Descriptors/DescriptorSetLayout.hpp>
//@@ step 15
#include <Pipelines/Pipeline.hpp>
//@@ step 14
#include <Resources/Buffer.hpp>
#include <Resources/Image.hpp>
//@@ step 17
#include <Resources/Sampler.hpp>
//@@ step 14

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
//@@ step 17
    /// What the second pass is pushed: 36 bytes. One entry a way, in the panels' order.
    struct Bars final
    {
        std::array<uint32_t, 4> bytes;   ///< the bytes the normal takes
        std::array<float, 4>    worst;   ///< the worst angle the packing turns a normal by, in degrees
        float                   shine;   ///< how sharp the copper's glint is
    };

//@@ step 14
private:
    FRG::Core::Result<void> MakeBall();
    FRG::Core::Result<void> MakeTargets();
//@@ step 15
    FRG::Core::Result<void> MakeFirstPass();
    void RecordFirstPass(VkCommandBuffer cb) const;
//@@ step 17
    FRG::Core::Result<void> MakeSecondPass();
//@@ step 18
    FRG::Core::Result<void> Measure();
//@@ step 14

    // Options.
    uint32_t dimples_{28u};          ///< dents around the ball
//@@ step 17
    float    shine_{300.f};          ///< how sharp the glint is: the sharper, the more a turned normal shows
//@@ step 18
    uint32_t directions_{100000u};   ///< directions the measurement tries
//@@ step 14

    std::optional<FRG::Resources::Buffer> vertices_;
    std::optional<FRG::Resources::Buffer> indices_;
    uint32_t                              indexCount_{0u};
    Scene                                 scene_{};

    VkExtent2D                                          extent_{};
    std::optional<FRG::Resources::Image>                albedo_;    ///< the copper, and a 1 where the ball is
    std::array<std::optional<FRG::Resources::Image>, 4> normals_;   ///< the normal, stored four ways
//@@ step 15
    std::optional<FRG::Pipelines::Pipeline>             pack_;      ///< ball.vert, pack.frag

//@@ step 17
    // The second pass.
    std::optional<FRG::Resources::Sampler>               sampler_;
    std::optional<FRG::Descriptors::DescriptorSetLayout> setLayout_;   ///< 0: albedo, 1 to 4: the normals
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    VkDescriptorSet                                      set_{VK_NULL_HANDLE};
    std::optional<FRG::Pipelines::Pipeline>              show_;        ///< screen.vert, show.frag
    Bars                                                 bars_{};
//@@ step 14
};

} // namespace Apps
//@@ end
