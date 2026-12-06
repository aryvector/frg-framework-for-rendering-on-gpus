// Leaves: falling leaves, each a square card with a leaf painted on it. The card's clear texels are cut away by an
// any-hit shader that reads the leaf's alpha, so a ray goes on through them to the leaves and the sky behind; the
// closest-hit shader colours the nearest leaf kept. The leaf is read at a level of its mip chain worked out by hand.
#pragma once

#include <Framework/App.hpp>
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Pipelines/Pipeline.hpp>
#include <RayTracing/AsBuild.hpp>
#include <Resources/Buffer.hpp>
#include <Resources/Image.hpp>
#include <Resources/Sampler.hpp>

namespace Apps
{

class Leaves final : public FRG::Framework::App
{
public:
    Leaves();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;

private:
    FRG::Core::Result<void> BuildScene();
    FRG::Core::Result<void> MakeLeaf();
    FRG::Core::Result<void> MakePicture();
    FRG::Core::Result<void> MakeSet();
    FRG::Core::Result<void> MakePipeline();
    FRG::Core::Result<void> MakeTable();

    std::optional<FRG::Resources::Buffer>                 vertices_;   ///< the card's vertices: the build's and the shaders'
    std::optional<FRG::Resources::Buffer>                 indices_;    ///< the card's indices: the same
    std::optional<FRG::RayTracing::AccelerationStructure> card_;       ///< a bottom level: one card, not opaque
    std::optional<FRG::RayTracing::AccelerationStructure> scene_;      ///< the top level: every leaf

    std::optional<FRG::Resources::Image>   leaf_;      ///< the leaf, with its mip chain
    std::optional<FRG::Resources::Sampler> sampler_;

    std::optional<FRG::Resources::Image>                 picture_;
    std::optional<FRG::Descriptors::DescriptorSetLayout> setLayout_;
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    VkDescriptorSet                                      set_{VK_NULL_HANDLE};
    std::optional<FRG::Pipelines::Pipeline>              pipeline_;

    std::optional<FRG::Resources::Buffer> table_;   ///< the shader binding table
    VkStridedDeviceAddressRegionKHR       raygenRegion_{}, missRegion_{}, hitRegion_{}, callableRegion_{};
};

} // namespace Apps
