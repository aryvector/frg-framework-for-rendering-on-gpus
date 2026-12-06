//@@ step 17
// Poster: a painted picture, its histogram counted in shared memory and drawn as bars, and a sweep of sizes checked.
#pragma once

#include <Framework/App.hpp>
//@@ step 19
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Pipelines/Compute.hpp>
#include <Pipelines/Pipeline.hpp>
//@@ step 21
#include <Resources/Buffer.hpp>
//@@ step 19
#include <Resources/Image.hpp>
//@@ step 17

namespace Apps
{

class Poster final : public FRG::Framework::App
{
public:
    Poster();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;
//@@ step 24

    /// The histogram of the picture's top-left @p width x @p height pixels, counted on the CPU from the picture's bytes
    /// (four a pixel, rows of @p stride pixels): 64 bins of (r + g + b) / 12. The reference the GPU is checked against.
    static std::array<uint32_t, 64> Count(const std::vector<std::byte>& rgba, uint32_t stride, uint32_t width,
                                          uint32_t height);
//@@ step 19

private:
//@@ step 24
    enum class Verdict { NotChecked, Match, Mismatch };

//@@ step 19
    FRG::Core::Result<void> MakePicture();
    FRG::Core::Result<void> Paint();
//@@ step 21
    FRG::Core::Result<void> MakeCounting();
//@@ step 23
    FRG::Core::Result<void> MakeBars();
//@@ step 24
    FRG::Core::Result<void> Sweep();
//@@ step 21
    void RecordCount(VkCommandBuffer cb, uint32_t width, uint32_t height) const;
//@@ step 19

    std::optional<FRG::Resources::Image>                 picture_;    ///< the painted picture, 470 x 250
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    std::optional<FRG::Descriptors::DescriptorSetLayout> paintLayout_;
    VkDescriptorSet                                      paintSet_{VK_NULL_HANDLE};
    std::optional<FRG::Pipelines::Pipeline>              paintPipeline_;
//@@ step 21
    std::optional<FRG::Resources::Buffer>                counts_;     ///< 64 uint32_t: the histogram the GPU counts
    std::optional<FRG::Descriptors::DescriptorSetLayout> countLayout_;
    VkDescriptorSet                                      countSet_{VK_NULL_HANDLE};
    std::optional<FRG::Pipelines::Pipeline>              countPipeline_;
//@@ step 23
    std::optional<FRG::Pipelines::Pipeline>              barsPipeline_;
//@@ step 24
    std::vector<Verdict>                                 verdicts_;   ///< one a case of the sweep
//@@ step 17
};

} // namespace Apps
//@@ end
