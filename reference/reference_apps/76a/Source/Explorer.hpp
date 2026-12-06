// Explorer: a map far larger than its memory, streamed a tile at a time. One sparse image holds the whole map; only the
// tiles near a moving camera have memory, within a budget of pages; a fragment shader asks, for every pixel, whether its
// tile has memory, and draws the map there or an unexplored chart where it has none.
#pragma once

#include <Framework/App.hpp>
#include <Descriptors/DescriptorSetLayout.hpp>
#include <GpuMemory/Sparse.hpp>
#include <GpuMemory/Streaming.hpp>
#include <Pipelines/Pipeline.hpp>
#include <Resources/Buffer.hpp>
#include <Resources/ImageView.hpp>
#include <Resources/Sampler.hpp>

#include <glm/glm.hpp>

namespace Apps
{

class Explorer final : public FRG::Framework::App
{
public:
    Explorer();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;
    FRG::Core::Result<void> Cleanup() override;

    /// What the fragment shader reads as its push constants: 20 bytes.
    struct View final
    {
        glm::vec2 camera;   ///< the camera's centre, in map coordinates (0 to 1 across the map)
        float     radius;   ///< the circle it wants, in map coordinates
        float     tiles;    ///< tiles across the map
        float     frame;    ///< this frame's number: the track is drawn up to it
    };

private:
    FRG::Core::Result<void> MakeMap();
    FRG::Core::Result<void> MakePages();
    FRG::Core::Result<void> MakeSet();
    FRG::Core::Result<void> MakePipeline();
    std::vector<uint32_t> WantedTiles(glm::vec2 camera) const;
    bool IsResident(uint32_t id) const;
    FRG::Core::Result<std::vector<uint32_t>> Stream(uint64_t frame, glm::vec2 camera);
    FRG::Core::Result<void> Upload(std::span<const uint32_t> loaded, VkCommandBuffer cb);

    // Options.
    uint32_t budget_{48u};    ///< pages: the most tiles with memory at once
    uint32_t uploads_{2u};    ///< the most tiles loaded in one frame
    uint32_t seed_{76u};      ///< the world

    // The map: a sparse image, its tiles as the device lays them out, and its view.
    VkImage                                   map_{VK_NULL_HANDLE};
    FRG::Resources::ImageDesc                 mapDesc_{};
    FRG::GpuMemory::SparseImageLayout         layout_{};
    uint32_t                                  tilesAcross_{0u};
    std::optional<FRG::Resources::ImageView>  mapView_;
    VkImageLayout                             mapLayout_{VK_IMAGE_LAYOUT_UNDEFINED};

    // The pages: one memory object of budget_ pages, which of them are free, and what is resident.
    VkDeviceMemory                            pages_{VK_NULL_HANDLE};
    std::vector<VkDeviceSize>                 freePages_;
    std::vector<FRG::GpuMemory::Streamable>   resident_;
    std::vector<VkDeviceSize>                 pageOf_;     ///< by tile id: its page's offset, while resident

    std::optional<FRG::Resources::Buffer>     staging_;   ///< this frame's uploads: lives until the next frame

    std::optional<FRG::Resources::Sampler>               sampler_;
    std::optional<FRG::Descriptors::DescriptorSetLayout> setLayout_;
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    VkDescriptorSet                                      set_{VK_NULL_HANDLE};
    std::optional<FRG::Pipelines::Pipeline>              pipeline_;
};

} // namespace Apps
