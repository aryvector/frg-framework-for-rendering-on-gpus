//@@ step 15
// ManyLamps: a floor under 64 little lamps hung in a grid, 48 of them lit at a time, seen from straight above, twice
// side by side. Every pixel estimates the light from all of them by next event estimation with one lamp a sample:
// chosen uniformly on the left, in proportion to its power on the right. The lamps are a table of slots that the
// shader reads by index; every frame a column of lamps goes out and another lights up, and the slots are recycled.
#pragma once

//@@ step 17
#include <Descriptors/BindlessIndex.hpp>
//@@ step 16
#include <Descriptors/DescriptorSetLayout.hpp>
//@@ step 15
#include <Framework/App.hpp>
//@@ step 16
#include <Pipelines/Compute.hpp>
#include <Pipelines/Pipeline.hpp>
#include <RayTracing/AsBuild.hpp>
//@@ step 17
#include <Resources/Buffer.hpp>
//@@ step 16
#include <Resources/Image.hpp>
//@@ step 15

namespace Apps
{

class ManyLamps final : public FRG::Framework::App
{
public:
    ManyLamps();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;
//@@ step 17

    static constexpr uint32_t kFixtures = 64u;   ///< 8 columns of 8 lamps
    static constexpr uint32_t kLit      = 48u;   ///< lamps lit at once: 6 columns
    static constexpr uint32_t kChanged  = 8u;    ///< lamps that go out, and lamps lit, every frame: a column each
    static constexpr uint32_t kNone     = ~0u;   ///< a fixture with no slot: its lamp is out

    /// One lamp, as the shader reads it from the table: 32 bytes.
    struct Lamp final
    {
        float centre[3];   ///< the middle of its square, which faces down
        float halfSide;
        float light[3];    ///< the light it sends, in each direction below it
        float weight;      ///< its power, as the choice by power weighs it: brightness times area
    };

    /// The lamps lit this frame, as the shader reads them: 512 bytes.
    struct LightList final
    {
        uint32_t slot[kFixtures];   ///< the first count entries: each lit lamp's slot in the table
        float    cdf[kFixtures];    ///< the running total of their weights, over the total: the last is 1
    };
//@@ step 16

    /// The shader's push constants: 20 bytes.
    struct Push final
    {
        uint32_t frame;     ///< this frame's index, for its random numbers
        uint32_t seed;      ///< mixed into every pixel's random numbers
        uint32_t samples;   ///< lamps chosen a pixel
        uint32_t count;     ///< lamps in the list
        float    total;     ///< the sum of their weights
    };
//@@ step 15

private:
//@@ step 16
    FRG::Core::Result<void> BuildScene();
    FRG::Core::Result<void> MakeBuffers();
    FRG::Core::Result<void> MakePipeline();
//@@ step 17
    FRG::Core::Result<void> LightColumn(uint32_t column);
    FRG::Core::Result<void> DarkenColumn(uint32_t column);
    FRG::Core::Result<float> WriteList(uint32_t& count);
//@@ step 15

    uint32_t samples_{64u};
    uint32_t seed_{140u};
//@@ step 16

    std::optional<FRG::RayTracing::AccelerationStructure> floor_, ball_, scene_;
    std::optional<FRG::Resources::Image>                  picture_;
//@@ step 17
    std::optional<FRG::Resources::Buffer>                 table_, list_;

    // The table's slots: live lamps, plus those changed in a frame times the frames in flight (Lesson 41).
    FRG::Descriptors::BindlessIndexAllocator slots_{kLit + kChanged * 1u, 1u};
    std::array<uint32_t, kFixtures>          slotOf_{};
//@@ step 16

    std::optional<FRG::Descriptors::DescriptorSetLayout> setLayout_;
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    VkDescriptorSet                                      set_{VK_NULL_HANDLE};
    std::optional<FRG::Pipelines::Pipeline>              shade_;
    FRG::Pipelines::DispatchSize                         groups_{};
//@@ step 15
};

} // namespace Apps
