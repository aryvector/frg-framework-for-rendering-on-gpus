// Glass: a stained-glass floor whose texture streams in from its smallest level up. One sparse image of 11 levels;
// each frame the next finer level gets memory of its own and its texels; the floor's fragment shader works out the
// level each pixel wants and reads the larger of that and the finest level there is.
#pragma once

#include <Framework/App.hpp>
#include <Descriptors/DescriptorSetLayout.hpp>
#include <GpuMemory/Sparse.hpp>
#include <Pipelines/Pipeline.hpp>
#include <Resources/Buffer.hpp>
#include <Resources/ImageView.hpp>
#include <Resources/Sampler.hpp>

namespace Apps
{

class Glass final : public FRG::Framework::App
{
public:
    Glass();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;
    FRG::Core::Result<void> Cleanup() override;

    /// What the fragment shader reads as its push constants: 8 bytes.
    struct Residency final
    {
        float firstResident;   ///< the finest level with memory: no read goes below it
        float levels;          ///< the texture's levels, for the bar of levels
    };

private:
    FRG::Core::Result<void> PaintLevels();
    FRG::Core::Result<void> MakeTexture();
    FRG::Core::Result<void> MakeSet();
    FRG::Core::Result<void> MakePipeline();
    FRG::Core::Result<void> StreamLevel(uint32_t level, VkCommandBuffer cb);
    FRG::Core::Result<void> StreamTail(VkCommandBuffer cb);
    FRG::Core::Result<void> Upload(uint32_t first, uint32_t last, VkCommandBuffer cb);

    // Options.
    uint32_t seed_{76u};           ///< which glass
    uint32_t levelsPerFrame_{1u};  ///< how many levels arrive each frame

    // Every level's texels as the image stores them, R5G6B5: made once, uploaded a level at a time.
    std::vector<std::vector<std::byte>> encoded_;

    // The texture: a sparse image, its tiles, its view, and the memory of each level that has arrived.
    VkImage                                  texture_{VK_NULL_HANDLE};
    FRG::Resources::ImageDesc                textureDesc_{};
    FRG::GpuMemory::SparseImageLayout        layout_{};
    std::optional<FRG::Resources::ImageView> textureView_;
    std::vector<VkDeviceMemory>              levelMemory_;   ///< one memory object a level, or the tail, that has arrived
    uint32_t                                 firstResident_{0u};   ///< levels from here to the last have memory
    VkImageLayout                            textureLayout_{VK_IMAGE_LAYOUT_UNDEFINED};

    std::vector<FRG::Resources::Buffer>      staging_;   ///< this frame's uploads: they live until the next frame

    std::optional<FRG::Resources::Sampler>               sampler_;
    std::optional<FRG::Descriptors::DescriptorSetLayout> setLayout_;
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    VkDescriptorSet                                      set_{VK_NULL_HANDLE};
    std::optional<FRG::Pipelines::Pipeline>              pipeline_;
};

} // namespace Apps
