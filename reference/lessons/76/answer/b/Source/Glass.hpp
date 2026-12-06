//@@ step 13
// Glass: a stained-glass floor whose texture streams in from its smallest level up. One sparse image of 11 levels;
// each frame the next finer level gets memory of its own and its texels; the floor's fragment shader works out the
// level each pixel wants and reads the larger of that and the finest level there is.
#pragma once

#include <Framework/App.hpp>
//@@ step 16
#include <Descriptors/DescriptorSetLayout.hpp>
//@@ step 15
#include <GpuMemory/Sparse.hpp>
//@@ step 16
#include <Pipelines/Pipeline.hpp>
//@@ step 18
#include <Resources/Buffer.hpp>
//@@ step 15
#include <Resources/ImageView.hpp>
//@@ step 16
#include <Resources/Sampler.hpp>
//@@ step 13

namespace Apps
{

class Glass final : public FRG::Framework::App
{
public:
    Glass();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;
//@@ step 15
    FRG::Core::Result<void> Cleanup() override;
//@@ step 16

    /// What the fragment shader reads as its push constants: 8 bytes.
    struct Residency final
    {
        float firstResident;   ///< the finest level with memory: no read goes below it
        float levels;          ///< the texture's levels, for the bar of levels
    };
//@@ step 14

private:
    FRG::Core::Result<void> PaintLevels();
//@@ step 15
    FRG::Core::Result<void> MakeTexture();
//@@ step 16
    FRG::Core::Result<void> MakeSet();
    FRG::Core::Result<void> MakePipeline();
//@@ step 17
    FRG::Core::Result<void> StreamLevel(uint32_t level, VkCommandBuffer cb);
    FRG::Core::Result<void> StreamTail(VkCommandBuffer cb);
//@@ step 18
    FRG::Core::Result<void> Upload(uint32_t first, uint32_t last, VkCommandBuffer cb);
//@@ step 14

    // Options.
    uint32_t seed_{76u};           ///< which glass
//@@ step 17
    uint32_t levelsPerFrame_{1u};  ///< how many levels arrive each frame
//@@ step 14

    // Every level's texels as the image stores them, R5G6B5: made once, uploaded a level at a time.
    std::vector<std::vector<std::byte>> encoded_;
//@@ step 15

    // The texture: a sparse image, its tiles, its view, and the memory of each level that has arrived.
    VkImage                                  texture_{VK_NULL_HANDLE};
    FRG::Resources::ImageDesc                textureDesc_{};
    FRG::GpuMemory::SparseImageLayout        layout_{};
    std::optional<FRG::Resources::ImageView> textureView_;
//@@ step 17
    std::vector<VkDeviceMemory>              levelMemory_;   ///< one memory object a level, or the tail, that has arrived
//@@ step 15
    uint32_t                                 firstResident_{0u};   ///< levels from here to the last have memory
//@@ step 16
    VkImageLayout                            textureLayout_{VK_IMAGE_LAYOUT_UNDEFINED};
//@@ step 18

    std::vector<FRG::Resources::Buffer>      staging_;   ///< this frame's uploads: they live until the next frame
//@@ step 16

    std::optional<FRG::Resources::Sampler>               sampler_;
    std::optional<FRG::Descriptors::DescriptorSetLayout> setLayout_;
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    VkDescriptorSet                                      set_{VK_NULL_HANDLE};
    std::optional<FRG::Pipelines::Pipeline>              pipeline_;
//@@ step 13
};

} // namespace Apps
//@@ end
