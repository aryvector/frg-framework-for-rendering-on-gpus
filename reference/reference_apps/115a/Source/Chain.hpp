// Chain: torus links closed into a ring. One bottom-level structure, the link; one instance of it for each link, in one
// top-level structure; a compute shader traces a ray for each pixel with a ray query.
#pragma once

#include <Framework/App.hpp>
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Pipelines/Compute.hpp>
#include <Pipelines/Pipeline.hpp>
#include <Resources/Buffer.hpp>
#include <Resources/Image.hpp>

#include <glm/glm.hpp>

namespace Apps
{

class Chain final : public FRG::Framework::App
{
public:
    Chain();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;
    FRG::Core::Result<void> Cleanup() override;

    /// One acceleration structure the app built: Vulkan's handle, the buffer it lives in, its address and its size.
    struct Structure final
    {
        VkAccelerationStructureKHR            handle{VK_NULL_HANDLE};
        std::optional<FRG::Resources::Buffer> storage;
        VkDeviceAddress                       address{0u};
        VkDeviceSize                          bytes{0u};
    };

    /// The shader's push constants: 68 bytes.
    struct Camera final
    {
        glm::mat4 clipToWorld;   ///< the inverse of projection x view: from clip space back to the world
        uint32_t  links;         ///< how many links: the shader spreads the colours over them
    };

private:
    FRG::Core::Result<void> MakeLink();
    FRG::Core::Result<void> BuildStructure(VkAccelerationStructureTypeKHR type,
                                           const VkAccelerationStructureGeometryKHR& geometry, uint32_t primitives,
                                           Structure& out);
    FRG::Core::Result<void> BuildLink();
    FRG::Core::Result<void> BuildChain();
    FRG::Core::Result<void> MakePicture();
    FRG::Core::Result<void> MakeSet();
    FRG::Core::Result<void> MakePipeline();

    // Options.
    uint32_t links_{12u};
    float    eyeAngle_{0.f};

    // The link's mesh, where a build reads it.
    std::optional<FRG::Resources::Buffer> vertices_;
    std::optional<FRG::Resources::Buffer> indices_;
    uint32_t                              vertexCount_{0u};
    uint32_t                              indexCount_{0u};

    Structure                             link_;        ///< the bottom level: one link
    std::optional<FRG::Resources::Buffer> instances_;   ///< the records the top level is built from
    Structure                             chain_;       ///< the top level: every link

    std::optional<FRG::Resources::Image>                 picture_;
    std::optional<FRG::Descriptors::DescriptorSetLayout> setLayout_;
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    VkDescriptorSet                                      set_{VK_NULL_HANDLE};
    std::optional<FRG::Pipelines::Pipeline>              pipeline_;
    FRG::Pipelines::DispatchSize                         groups_{};
};

} // namespace Apps
