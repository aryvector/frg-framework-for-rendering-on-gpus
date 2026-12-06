// ClayCity: a city of boxes in an even sky, drawn as clay. Each frame a compute shader sends one ray query from the
// camera through each pixel and one short occlusion ray from what it hits, and adds the answer, 0 or 1, to the pixel's
// running sum; it also keeps the pixel's guides: what it hit, which way that faces, how far it is. A second shader
// divides the sum by the frames so far and averages each pixel with its neighbours on the same face of the same surface.
#pragma once

#include <Framework/App.hpp>
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Pipelines/Compute.hpp>
#include <Pipelines/Pipeline.hpp>
#include <RayTracing/AsBuild.hpp>
#include <Resources/Buffer.hpp>
#include <Resources/Image.hpp>

namespace Apps
{

class ClayCity final : public FRG::Framework::App
{
public:
    ClayCity();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;

    /// The two shaders' push constants: 20 bytes.
    struct Push final
    {
        uint32_t width;    ///< the picture's size: trace.comp has no image to ask it of
        uint32_t height;
        uint32_t frame;    ///< this frame's number, from 0: it turns the directions, and the sums hold frame + 1 rays
        int32_t  radius;   ///< the filter's radius in pixels; 0 is no filter
        uint32_t edges;    ///< 1: the edge-aware filter; 0: the plain Gaussian
    };

private:
    FRG::Core::Result<void> BuildCity();
    FRG::Core::Result<void> MakeBuffers();
    FRG::Core::Result<void> MakeSets();
    FRG::Core::Result<void> MakePipelines();

    int32_t radius_{3};
    bool    plain_{false};

    std::optional<FRG::RayTracing::AccelerationStructure> ground_, box_, city_;
    std::optional<FRG::Resources::Buffer>                 pixels_;    ///< a running sum and the guides, each pixel
    std::optional<FRG::Resources::Image>                  picture_;

    std::optional<FRG::Descriptors::DescriptorSetLayout> setLayout_;
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    VkDescriptorSet                                      set_{VK_NULL_HANDLE};
    std::optional<FRG::Pipelines::Pipeline>              trace_, filter_;
    FRG::Pipelines::DispatchSize                         groups_{};
};

} // namespace Apps
