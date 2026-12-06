//@@ step 14
// Soup: 64 strands of 64 particles swimming in a bowl. One buffer holds two arrays of positions, a ring of two, and an
// array of colours; a compute shader moves the particles from one array into the other, and the points are drawn from
// the array written, the positions and the colours each read through an address of its own.
#pragma once

#include <Framework/App.hpp>
//@@ step 16
#include <Pipelines/Compute.hpp>
#include <Pipelines/Pipeline.hpp>
#include <Presentation/FrameRing.hpp>
//@@ step 15
#include <Resources/Buffer.hpp>
//@@ step 14

namespace Apps
{

class Soup final : public FRG::Framework::App
{
public:
    Soup();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;
//@@ step 16

    /// What the compute shader is pushed: 24 bytes.
    struct Move final
    {
        VkDeviceAddress read;      ///< the positions the frame reads
        VkDeviceAddress written;   ///< the positions it writes
        float           time;      ///< the time of the positions written, in frames
        float           follow;    ///< how far a particle goes towards the one ahead of it
    };
//@@ step 17
    /// What the vertex shader is pushed: 24 bytes.
    struct Draw final
    {
        VkDeviceAddress positions;
        VkDeviceAddress colours;
        float           size[2];   ///< the target's width and height
    };
//@@ step 15

private:
    FRG::Core::Result<void> MakeSoup();
//@@ step 16
    FRG::Core::Result<void> MakeMove();
//@@ step 17
    FRG::Core::Result<void> MakeDraw();
//@@ step 16

    // Options.
    float follow_{0.5f};

    FRG::Presentation::FrameRing            ring_{2u};
//@@ step 15
    std::optional<FRG::Resources::Buffer>   soup_;
    std::array<VkDeviceAddress, 2>          positions_{};
    VkDeviceAddress                         colours_{0u};
//@@ step 16
    std::optional<FRG::Pipelines::Pipeline> move_;
//@@ step 17
    std::optional<FRG::Pipelines::Pipeline> draw_;
//@@ step 16
    FRG::Pipelines::DispatchSize            groups_{};
//@@ step 14
};

} // namespace Apps
//@@ end
