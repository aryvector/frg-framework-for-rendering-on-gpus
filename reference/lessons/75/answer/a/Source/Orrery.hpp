//@@ step 8
// Orrery: a chain of bodies, each orbiting the one before it, kept as a linked list in one buffer and walked by address
// in the vertex shaders; drawn with no descriptor set at all, the list's address pushed; 4 samples a pixel.
#pragma once

#include <Framework/App.hpp>
//@@ step 11
#include <Pipelines/Pipeline.hpp>
//@@ step 9
#include <Resources/Buffer.hpp>
//@@ step 13
#include <Resources/Image.hpp>
//@@ step 8

namespace Apps
{

class Orrery final : public FRG::Framework::App
{
public:
    Orrery();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;
//@@ step 9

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
//@@ step 11
    /// What both vertex shaders are pushed: 24 bytes.
    struct Push final
    {
        VkDeviceAddress head;      ///< the first body's node
        float           size[2];   ///< the target's width and height
        float           time;      ///< the frame's index
        uint32_t        trail;     ///< points in a trail
    };
//@@ step 9

private:
    FRG::Core::Result<void> MakeChain();
//@@ step 13
    FRG::Core::Result<void> MakeSamples();
//@@ step 11
    FRG::Core::Result<void> MakePipelines();

    // Options.
    uint32_t trail_{720u};
//@@ step 9

    std::optional<FRG::Resources::Buffer>   pool_;
    VkDeviceAddress                         head_{0u};
//@@ step 13
    VkSampleCountFlagBits                   samples_{VK_SAMPLE_COUNT_1_BIT};
    std::optional<FRG::Resources::Image>    samplesImage_;
//@@ step 11
    std::optional<FRG::Pipelines::Pipeline> bodies_;
//@@ step 12
    std::optional<FRG::Pipelines::Pipeline> trails_;
//@@ step 8
};

} // namespace Apps
//@@ end
