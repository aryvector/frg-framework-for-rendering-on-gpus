// Orrery: a chain of bodies, each orbiting the one before it, kept as a linked list in one buffer and walked by address
// in the vertex shaders; drawn with no descriptor set at all, the list's address pushed; 4 samples a pixel.
#pragma once

#include <Framework/App.hpp>
#include <Pipelines/Pipeline.hpp>
#include <Resources/Buffer.hpp>
#include <Resources/Image.hpp>

namespace Apps
{

class Orrery final : public FRG::Framework::App
{
public:
    Orrery();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;

    /// One body, as the shaders' Node reference reads it (std430): 32 bytes, the next body's address first.
    struct Node final
    {
        VkDeviceAddress next;     ///< the next body's node; 0 ends the chain
        float           orbit;    ///< its distance from the body before it, in pixels
        float           size;     ///< its radius, in pixels
        float           phase;    ///< its angle at time 0, in radians
        float           speed;    ///< radians a frame
        uint32_t        colour;   ///< 8-bit red, green, blue, alpha, red in the lowest byte
        uint32_t        unused;
    };
    /// What both vertex shaders are pushed: 24 bytes.
    struct Push final
    {
        VkDeviceAddress head;      ///< the first body's node
        float           size[2];   ///< the target's width and height
        float           time;      ///< the frame's index
        uint32_t        trail;     ///< points in a trail
    };

private:
    FRG::Core::Result<void> MakeChain();
    FRG::Core::Result<void> MakeSamples();
    FRG::Core::Result<void> MakePipelines();

    // Options.
    uint32_t trail_{720u};

    std::optional<FRG::Resources::Buffer>   pool_;
    VkDeviceAddress                         head_{0u};
    VkSampleCountFlagBits                   samples_{VK_SAMPLE_COUNT_1_BIT};
    std::optional<FRG::Resources::Image>    samplesImage_;
    std::optional<FRG::Pipelines::Pipeline> bodies_;
    std::optional<FRG::Pipelines::Pipeline> trails_;
};

} // namespace Apps
