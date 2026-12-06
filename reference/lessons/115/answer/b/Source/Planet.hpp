//@@ step 15
// Planet: a chequered planet, its moon and a lamp over a chequered floor. Two bottom-level structures, a sphere and a
// plane; four instances of them in one top level, each with a custom index (its material) and a mask (which rays see it).
#pragma once

#include <Framework/App.hpp>
//@@ step 17
#include <Common/Shapes.hpp>
//@@ step 19
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Pipelines/Compute.hpp>
#include <Pipelines/Pipeline.hpp>
//@@ step 17
#include <Resources/Buffer.hpp>
//@@ step 19
#include <Resources/Image.hpp>
//@@ step 18

#include <glm/glm.hpp>
//@@ step 15

namespace Apps
{

class Planet final : public FRG::Framework::App
{
public:
    Planet();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;
//@@ step 17
    FRG::Core::Result<void> Cleanup() override;

    /// One acceleration structure the app built: Vulkan's handle, the buffer it lives in, its address and its size.
    struct Structure final
    {
        VkAccelerationStructureKHR            handle{VK_NULL_HANDLE};
        std::optional<FRG::Resources::Buffer> storage;
        VkDeviceAddress                       address{0u};
        VkDeviceSize                          bytes{0u};
    };

    /// One mesh where a build reads it.
    struct MeshBuffers final
    {
        std::optional<FRG::Resources::Buffer> vertices;
        std::optional<FRG::Resources::Buffer> indices;
    };
//@@ step 19

    /// The shader's push constants: 16 bytes.
    struct Light final
    {
        glm::vec3 position;   ///< the lamp's centre, in the world
        float     unused;
    };
//@@ step 15

private:
//@@ step 17
    FRG::Core::Result<void> BuildStructure(VkAccelerationStructureTypeKHR type,
                                           const VkAccelerationStructureGeometryKHR& geometry, uint32_t primitives,
                                           Structure& out);
    FRG::Core::Result<void> BuildBottom(const FRG::Common::Mesh& mesh, MeshBuffers& buffers, Structure& out);
//@@ step 18
    FRG::Core::Result<void> BuildScene();
    [[nodiscard]] glm::vec3 LampPosition() const;
//@@ step 19
    FRG::Core::Result<void> MakePicture();
    FRG::Core::Result<void> MakeSet();
    FRG::Core::Result<void> MakePipeline();
//@@ step 17

//@@ step 15
    // Options.
    float tilt_{23.f};
    float spin_{20.f};
    float lampAngle_{35.f};
//@@ step 17

    MeshBuffers sphereMesh_, planeMesh_;
    Structure   sphere_;   ///< a bottom level: the sphere of radius 1
    Structure   plane_;    ///< a bottom level: the square of side 1
//@@ step 18
    std::optional<FRG::Resources::Buffer> instances_;   ///< the records the top level is built from
    Structure                             scene_;       ///< the top level
//@@ step 19

    std::optional<FRG::Resources::Image>                 picture_;
    std::optional<FRG::Descriptors::DescriptorSetLayout> setLayout_;
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    VkDescriptorSet                                      set_{VK_NULL_HANDLE};
    std::optional<FRG::Pipelines::Pipeline>              pipeline_;
    FRG::Pipelines::DispatchSize                         groups_{};
//@@ step 15
};

} // namespace Apps
//@@ end
