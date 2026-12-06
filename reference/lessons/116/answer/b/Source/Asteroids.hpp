//@@ step 14
// Asteroids: a lumpy moon in a belt of tumbling rocks, and four pairs of bars. Three rock meshes, each in a bottom-level
// structure built to allow compaction; their compacted sizes asked for with a query; each copied into a structure of
// that size, and the originals freed. The top level names the compacted copies. A compute shader traces one ray for
// each pixel, reads the struck triangle's corners by their buffers' addresses for its normal, and draws the sizes before
// and after compaction as bars.
#pragma once

#include <Framework/App.hpp>
//@@ step 17
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Pipelines/Compute.hpp>
#include <Pipelines/Pipeline.hpp>
//@@ step 16
#include <Resources/Buffer.hpp>
//@@ step 17
#include <Resources/Image.hpp>

#include <glm/glm.hpp>
//@@ step 14

namespace Apps
{

class Asteroids final : public FRG::Framework::App
{
public:
    Asteroids();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;
//@@ step 16
    FRG::Core::Result<void> Cleanup() override;

    /// One acceleration structure the app built: Vulkan's handle, the buffer it lives in, its address and its size.
    struct Structure final
    {
        VkAccelerationStructureKHR            handle{VK_NULL_HANDLE};
        std::optional<FRG::Resources::Buffer> storage;
        VkDeviceAddress                       address{0u};
        VkDeviceSize                          bytes{0u};
    };

    /// One rock: its mesh where a build and the shader read it, and its structure, as built and then compacted.
    struct Rock final
    {
        std::optional<FRG::Resources::Buffer> points;
        std::optional<FRG::Resources::Buffer> indices;
        VkDeviceAddress                       pointsAddress{0u};
        VkDeviceAddress                       indicesAddress{0u};
        uint32_t                              triangles{0u};
//@@ step 16 until 19
        Structure                             built;       ///< the structure the top level names
//@@ step 19
        Structure                             built;       ///< as built: freed once compacted
        Structure                             compacted;   ///< the copy the top level names
//@@ step 16
    };
//@@ step 17

    /// The shader's push constants: 128 bytes, the least every GPU allows.
    struct Frame final
    {
        glm::mat4       clipToWorld;   ///< the inverse of projection x view: from clip space back to the world
        glm::vec4       kept;          ///< compacted size / built size: rocks 0, 1, 2, and all three together
        VkDeviceAddress points[3];     ///< each rock's points, three floats each
        VkDeviceAddress indices[3];    ///< each rock's indices, three for each triangle
    };
//@@ step 14

private:
//@@ step 16
    FRG::Core::Result<void> MakeRocks();
    FRG::Core::Result<void> BuildStructure(VkAccelerationStructureTypeKHR type,
                                           const VkAccelerationStructureGeometryKHR& geometry, uint32_t primitives,
                                           VkBuildAccelerationStructureFlagsKHR flags, Structure& out);
    FRG::Core::Result<void> MakeStructure(VkAccelerationStructureTypeKHR type, VkDeviceSize bytes, Structure& out);
    FRG::Core::Result<void> BuildRocks();
//@@ step 18
    FRG::Core::Result<void> AskCompactedSizes();
//@@ step 19
    FRG::Core::Result<void> Compact();
//@@ step 17
    FRG::Core::Result<void> BuildBelt();
    FRG::Core::Result<void> MakePicture();
    FRG::Core::Result<void> MakeSet();
    FRG::Core::Result<void> MakePipeline();
//@@ step 14

    // Options.
    uint32_t count_{150u};
    float    tilt_{14.f};
//@@ step 16

    std::array<Rock, 3>                   rocks_;
//@@ step 18
    std::array<VkDeviceSize, 3>           compactedBytes_{};   ///< what the query said, rock by rock
//@@ step 17
    std::optional<FRG::Resources::Buffer> instances_;          ///< the records the top level is built from
    Structure                             belt_;               ///< the top level
    glm::vec4                             kept_{0.f};          ///< what the bars show: Frame::kept

    std::optional<FRG::Resources::Image>                 picture_;
    std::optional<FRG::Descriptors::DescriptorSetLayout> setLayout_;
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    VkDescriptorSet                                      set_{VK_NULL_HANDLE};
    std::optional<FRG::Pipelines::Pipeline>              pipeline_;
    FRG::Pipelines::DispatchSize                         groups_{};
//@@ step 14
};

} // namespace Apps
//@@ end
