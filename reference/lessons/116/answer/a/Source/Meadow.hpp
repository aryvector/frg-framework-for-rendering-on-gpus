//@@ step 8
// Meadow: a field of grass swaying in the wind, and a leaf blown across it. All the blades are one mesh in one
// bottom-level structure, built once and refitted every frame to the blades' new shape; the leaf is a second bottom
// level, never changed. The top level, one instance of each, is updated every frame after the refit: the leaf has moved,
// and the meadow's bounds have changed. A compute shader traces one ray for each pixel; its descriptors are pushed into
// each frame's command buffer.
#pragma once

#include <Framework/App.hpp>
//@@ step 12
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Pipelines/Compute.hpp>
#include <Pipelines/Pipeline.hpp>
//@@ step 10
#include <RayTracing/AccelerationInputs.hpp>
#include <Resources/Buffer.hpp>
//@@ step 12
#include <Resources/Image.hpp>
//@@ step 10

#include <glm/glm.hpp>
//@@ step 8

namespace Apps
{

class Meadow final : public FRG::Framework::App
{
public:
    Meadow();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;
//@@ step 10
    FRG::Core::Result<void> Cleanup() override;

    /// One acceleration structure the app built: Vulkan's handle, the buffer it lives in, its address, its size, the
    /// flags it was built with, and the scratch an update of it needs.
    struct Structure final
    {
        VkAccelerationStructureKHR            handle{VK_NULL_HANDLE};
        std::optional<FRG::Resources::Buffer> storage;
        VkDeviceAddress                       address{0u};
        VkDeviceSize                          bytes{0u};
        VkBuildAccelerationStructureFlagsKHR  flags{0u};
        std::optional<FRG::Resources::Buffer> updateScratch;
        VkDeviceAddress                       updateScratchAddress{0u};
    };

    /// One blade where it grows: its root, its height and which way its flat side faces (given in the README).
    struct Blade final
    {
        glm::vec2 root;     ///< x and z on the ground
        float     height;
        float     facing;   ///< radians about y
    };
//@@ step 12

    /// The shader's push constants: 64 bytes.
    struct Camera final
    {
        glm::mat4 clipToWorld;   ///< the inverse of projection x view: from clip space back to the world
    };
//@@ step 8

private:
//@@ step 11
    [[nodiscard]] FRG::RayTracing::AsInstanceDesc LeafInstance(float seconds) const;
//@@ step 10
    FRG::Core::Result<void> MakeMeadow();
//@@ step 11
    FRG::Core::Result<void> MakeLeaf();
//@@ step 10
    FRG::Core::Result<void> BuildStructure(VkAccelerationStructureTypeKHR type,
                                           const VkAccelerationStructureGeometryKHR& geometry, uint32_t primitives,
                                           VkBuildAccelerationStructureFlagsKHR flags, Structure& out);
//@@ step 13
    void RecordUpdate(VkCommandBuffer cb, VkAccelerationStructureTypeKHR type,
                      const VkAccelerationStructureGeometryKHR& geometry, uint32_t primitives,
                      const Structure& structure) const;
//@@ step 10
    FRG::Core::Result<void> BuildGrass();
//@@ step 11
    FRG::Core::Result<void> BuildLeaf();
    FRG::Core::Result<void> BuildField();
//@@ step 12
    FRG::Core::Result<void> MakePicture();
    FRG::Core::Result<void> MakeSetLayout();
    FRG::Core::Result<void> MakePipeline();
//@@ step 8

    // Options.
    float wind_{0.6f};
//@@ step 10

    // The blades, and their mesh as the CPU last shaped it: written into vertices_ before every refit.
    std::vector<Blade>     blades_;
    std::vector<glm::vec3> points_;

    std::optional<FRG::Resources::Buffer> vertices_;
    std::optional<FRG::Resources::Buffer> indices_;
    FRG::RayTracing::BlasGeometry         grassGeometry_{};   ///< the blades' triangles, for the build and every refit
    Structure                             grass_;             ///< a bottom level: every blade
//@@ step 11
    std::optional<FRG::Resources::Buffer> leafVertices_;
    std::optional<FRG::Resources::Buffer> leafIndices_;
    FRG::RayTracing::BlasGeometry         leafGeometry_{};
    Structure                             leaf_;              ///< a bottom level: the leaf
    std::vector<VkAccelerationStructureInstanceKHR> records_;  ///< the meadow's and the leaf's, as last written
    std::optional<FRG::Resources::Buffer> instances_;         ///< the records the top level is built from
    VkDeviceSize                          recordsAt_{0u};     ///< where in instances_ they start: a multiple of 16
    VkAccelerationStructureGeometryKHR    fieldGeometry_{};   ///< the instances, for the build and every update
    Structure                             field_;             ///< the top level
//@@ step 12

    std::optional<FRG::Resources::Image>                 picture_;
    std::optional<FRG::Descriptors::DescriptorSetLayout> setLayout_;
    std::optional<FRG::Pipelines::Pipeline>              pipeline_;
    FRG::Pipelines::DispatchSize                         groups_{};
//@@ step 8
};

} // namespace Apps
//@@ end
