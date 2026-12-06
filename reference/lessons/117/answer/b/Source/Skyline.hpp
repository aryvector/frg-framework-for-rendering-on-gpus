//@@ step 14
// Skyline: a city of 256 towers that never moves, and drones that fly through it. The towers are one top level, built
// once in Setup; the drones another, rebuilt every frame, small and cheap. Each frame's drones are built into a slot of
// a ring of two, so the last frame's are still there: the shader traces both levels, and the last frame's drones as a
// faint trail.
#pragma once

#include <Framework/App.hpp>
//@@ step 16
#include <Common/Shapes.hpp>
//@@ step 17
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Pipelines/Compute.hpp>
#include <Pipelines/Pipeline.hpp>
#include <Presentation/FrameRing.hpp>
//@@ step 16
#include <RayTracing/AccelerationInputs.hpp>
#include <Resources/Buffer.hpp>
//@@ step 14
#include <Resources/Image.hpp>

//@@ step 16
#include <glm/glm.hpp>

//@@ step 14
namespace Apps
{

class Skyline final : public FRG::Framework::App
{
public:
    Skyline();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;
//@@ step 16
    FRG::Core::Result<void> Cleanup() override;

    /// One acceleration structure the app made: Vulkan's handle, the buffer it lives in, its address, the flags it is
    /// built with, and the scratch its builds use, kept for the builds of every frame.
    struct Structure final
    {
        VkAccelerationStructureKHR            handle{VK_NULL_HANDLE};
        std::optional<FRG::Resources::Buffer> storage;
        VkDeviceAddress                       address{0u};
        VkBuildAccelerationStructureFlagsKHR  flags{0u};
        std::optional<FRG::Resources::Buffer> scratch;
        VkDeviceAddress                       scratchAddress{0u};
    };

    /// One tower where it stands (given in the README).
    struct Tower final
    {
        glm::vec2 at;       ///< x and z of its middle
        float     height;
        uint32_t  colour;   ///< 0 to 3: its custom index
    };

//@@ step 17
    /// What a frame of the ring owns: the drones' records the CPU writes, the top level built from them, and the
    /// descriptor set that binds it as this frame's and the other slot's as the last frame's.
    struct Slot final
    {
        std::optional<FRG::Resources::Buffer> records;
        VkDeviceSize                          recordsAt{0u};   ///< where in records they start: a multiple of 16
        VkAccelerationStructureGeometryKHR    geometry{};
        Structure                             drones;
        VkDescriptorSet                       set{VK_NULL_HANDLE};
    };

//@@ step 14
private:
//@@ step 16
    FRG::Core::Result<void> CreateStructure(VkAccelerationStructureTypeKHR type,
                                            const VkAccelerationStructureGeometryKHR& geometry, uint32_t primitives,
                                            VkBuildAccelerationStructureFlagsKHR flags, Structure& out);
    void RecordBuild(VkCommandBuffer cb, VkAccelerationStructureTypeKHR type,
                     const VkAccelerationStructureGeometryKHR& geometry, uint32_t primitives,
                     const Structure& structure) const;
    FRG::Core::Result<void> BuildNow(VkAccelerationStructureTypeKHR type,
                                     const VkAccelerationStructureGeometryKHR& geometry, uint32_t primitives,
                                     const Structure& structure);
    FRG::Core::Result<void> MakeShape(const FRG::Common::Mesh& mesh, const char* name, Structure& out);
    FRG::Core::Result<void> MakeShapes();
    FRG::Core::Result<void> MakeCity();
//@@ step 17
    FRG::Core::Result<void> MakeRing();
    FRG::Core::Result<void> WriteDrones(uint64_t frame, Slot& slot) const;
    FRG::Core::Result<void> MakePicture();
    FRG::Core::Result<void> MakeSets();
    FRG::Core::Result<void> MakePipeline();
//@@ step 14

    // Options.
    uint32_t drones_{6u};

//@@ step 16
    // The two shapes: a cube for every tower, a sphere for every drone. Each a bottom level, built once.
    std::vector<FRG::Resources::Buffer> shapeBuffers_;
    Structure                           cube_;
    Structure                           sphere_;

    // The city: one top level of every tower, built once.
    std::optional<FRG::Resources::Buffer> cityRecords_;
    VkAccelerationStructureGeometryKHR    cityGeometry_{};
    Structure                             city_;
    uint32_t                              towers_{0u};

//@@ step 17
    // The drones: a ring of two slots, frame f's in slot SlotFor(f).
    FRG::Presentation::FrameRing ring_{2u};
    std::array<Slot, 2>          slots_;

    std::optional<FRG::Resources::Image>                 picture_;
    std::optional<FRG::Descriptors::DescriptorSetLayout> setLayout_;
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    std::optional<FRG::Pipelines::Pipeline>              pipeline_;
    FRG::Pipelines::DispatchSize                         groups_{};
//@@ step 14
};

} // namespace Apps
