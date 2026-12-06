//@@ step 14
// ReservoirDebug: a floor and three blocks under 64 little lamps in a grid, 40 lit at a time, seen from straight above.
// Every pixel keeps one lamp in a reservoir (ReSTIR's resampling) and stores the reservoir in a buffer. The left half is
// the floor lit through those reservoirs; the right half is a debug view of the same buffer, a heat-map of how much of
// each point's light its kept lamp gives. The app reads the buffer back and checks every reservoir by hand, with seven
// tiles to show the verdicts.
#pragma once

//@@ step 15
#include <Descriptors/BindlessIndex.hpp>
#include <Descriptors/DescriptorSetLayout.hpp>
//@@ step 14
#include <Framework/App.hpp>
//@@ step 15
#include <PathTracing/Reservoir.hpp>
#include <Pipelines/Compute.hpp>
#include <Pipelines/Pipeline.hpp>
#include <RayTracing/AsBuild.hpp>
#include <Resources/Buffer.hpp>
#include <Resources/Image.hpp>
//@@ step 14

namespace Apps
{

class ReservoirDebug final : public FRG::Framework::App
{
public:
    ReservoirDebug();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;
//@@ step 15

    static constexpr uint32_t kFixtures = 64u;   ///< 8 rows of 8 lamps
    static constexpr uint32_t kLit      = 40u;   ///< lamps lit at once: 5 rows
    static constexpr uint32_t kChanged  = 8u;    ///< lamps that go out, and lamps lit, every frame: a row each
//@@ step 16
    static constexpr uint32_t kNone     = ~0u;   ///< a fixture with no slot: its lamp is out
//@@ step 15

    /// One lamp, as the shader reads it from the table: 32 bytes.
    struct Lamp final
    {
        float position[3];
        float range;          ///< it lights nothing further away than this
        float intensity[3];   ///< the light it sends in every direction
        float brightness;     ///< the luminance of its intensity, 0.2126 r + 0.7152 g + 0.0722 b
    };

    /// The lamps lit this frame, as the shader reads them: 256 bytes.
    struct LightList final
    {
        uint32_t slot[kFixtures];   ///< the first count entries: each lit lamp's slot in the table
    };

    /// The shader's push constants: 24 bytes.
    struct Push final
    {
        uint32_t frame;        ///< this frame's index, for its random numbers
        uint32_t seed;         ///< mixed into every pixel's random numbers
        uint32_t count;        ///< lamps in the list
        uint32_t candidates;   ///< lamps a reservoir weighs
        uint32_t pass;         ///< 0: the reservoirs and the left half; 1: the heat-map and the tiles
        uint32_t tiles;        ///< two bits a tile: 0 not checked yet, 1 passed, 2 failed
    };
//@@ step 18

    /// What can be wrong with one reservoir: a bit each (the five rules of Lesson 149, written by hand).
    enum Problem : uint32_t
    {
        kNotFinite          = 1u,    ///< W or the weight sum is NaN or infinite
        kNegative           = 2u,    ///< W or the weight sum below zero
        kLampNotLit         = 4u,    ///< W above zero, but its slot holds no lamp lit this frame
        kCountOverCap       = 8u,    ///< more candidates than a reservoir weighs
        kWeightWithoutCount = 16u,   ///< W above zero with no candidate seen
    };

    /// The problems of @p r: @p lit says, for each slot of the table, whether it holds a lamp lit now.
    static uint32_t Problems(const FRG::PathTracing::GpuReservoir& r, std::span<const bool> lit, uint32_t cap);
//@@ step 14

private:
//@@ step 15
    FRG::Core::Result<void> BuildScene();
    FRG::Core::Result<void> MakeBuffers();
    FRG::Core::Result<void> MakePipeline();
//@@ step 16
    FRG::Core::Result<void> LightRow(uint32_t row);
    FRG::Core::Result<void> DarkenRow(uint32_t row);
    FRG::Core::Result<uint32_t> WriteList();
//@@ step 18
    FRG::Core::Result<uint32_t> CheckReservoirs(uint64_t frame);
//@@ step 14

    uint32_t candidates_{32u};
    uint32_t seed_{146u};
//@@ step 15

    std::optional<FRG::RayTracing::AccelerationStructure> floor_, block_, scene_;
    std::optional<FRG::Resources::Image>                  picture_;
    std::optional<FRG::Resources::Buffer>                 table_, list_, reservoirs_;

    // The table's slots: live lamps, plus those changed in a frame times the frames in flight (Lesson 41).
    FRG::Descriptors::BindlessIndexAllocator slots_{kLit + kChanged * 1u, 1u};
//@@ step 16
    std::array<uint32_t, kFixtures>          slotOf_{};
//@@ step 15

    std::optional<FRG::Descriptors::DescriptorSetLayout> setLayout_;
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    VkDescriptorSet                                      set_{VK_NULL_HANDLE};
    std::optional<FRG::Pipelines::Pipeline>              shade_;
    FRG::Pipelines::DispatchSize                         groups_{};
//@@ step 14
};

} // namespace Apps
