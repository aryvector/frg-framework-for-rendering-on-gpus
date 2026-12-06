// Soup: 64 strands of 64 particles swimming in a bowl. One buffer holds two arrays of positions, a ring of two, and an
// array of colours; a compute shader moves the particles from one array into the other, and the points are drawn from
// the array written, the positions and the colours each read through an address of its own.
#pragma once

#include <Framework/App.hpp>
#include <Pipelines/Compute.hpp>
#include <Pipelines/Pipeline.hpp>
#include <Presentation/FrameRing.hpp>
#include <Resources/Buffer.hpp>

namespace Apps
{

class Soup final : public FRG::Framework::App
{
public:
    Soup();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;

    /// What the compute shader is pushed: 24 bytes.
    struct Move final
    {
        VkDeviceAddress read;      ///< the positions the frame reads
        VkDeviceAddress written;   ///< the positions it writes
        float           time;      ///< the time of the positions written, in frames
        float           follow;    ///< how far a particle goes towards the one ahead of it
    };
    /// What the vertex shader is pushed: 24 bytes.
    struct Draw final
    {
        VkDeviceAddress positions;
        VkDeviceAddress colours;
        float           size[2];   ///< the target's width and height
    };

private:
    FRG::Core::Result<void> MakeSoup();
    FRG::Core::Result<void> MakeMove();
    FRG::Core::Result<void> MakeDraw();

    // Options.
    float follow_{0.5f};

    FRG::Presentation::FrameRing            ring_{2u};
    std::optional<FRG::Resources::Buffer>   soup_;
    std::array<VkDeviceAddress, 2>          positions_{};
    VkDeviceAddress                         colours_{0u};
    std::optional<FRG::Pipelines::Pipeline> move_;
    std::optional<FRG::Pipelines::Pipeline> draw_;
    FRG::Pipelines::DispatchSize            groups_{};
};

} // namespace Apps
