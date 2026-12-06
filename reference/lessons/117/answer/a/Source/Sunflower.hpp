//@@ step 8
// Sunflower: a head of seeds that grows a ring every second frame and swirls every frame. All the seeds are one mesh in
// one bottom-level structure: on a frame that added seeds it is rebuilt, on any other it is refitted, and a GPU timer
// measures each. The shader traces the head and draws the measured times as a bar chart, one bar a frame.
#pragma once

#include <Framework/App.hpp>
//@@ step 11
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Pipelines/Compute.hpp>
#include <Pipelines/Pipeline.hpp>
//@@ step 13
#include <Profiling/Timestamps.hpp>
//@@ step 10
#include <RayTracing/AccelerationInputs.hpp>
#include <Resources/Buffer.hpp>
//@@ step 8
#include <Resources/Image.hpp>

//@@ step 10
#include <glm/glm.hpp>

//@@ step 8
namespace Apps
{

class Sunflower final : public FRG::Framework::App
{
public:
    Sunflower();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;
//@@ step 10
    FRG::Core::Result<void> Cleanup() override;

    /// One acceleration structure the app made: Vulkan's handle, the buffer it lives in, its address, the flags it is
    /// built with, and the scratch its builds and its updates use, made once for the largest scene it will hold.
    struct Structure final
    {
        VkAccelerationStructureKHR            handle{VK_NULL_HANDLE};
        std::optional<FRG::Resources::Buffer> storage;
        VkDeviceAddress                       address{0u};
        VkBuildAccelerationStructureFlagsKHR  flags{0u};
        std::optional<FRG::Resources::Buffer> buildScratch;
        VkDeviceAddress                       buildScratchAddress{0u};
        std::optional<FRG::Resources::Buffer> updateScratch;
        VkDeviceAddress                       updateScratchAddress{0u};
    };

//@@ step 13
    /// What a frame's bottom level was given: a build or an update (a refit), of how many triangles.
    enum class Work : uint32_t { Rebuild = 1u, Refit = 2u };

    /// One bar of the chart: a frame's work and the time the timer measured for it, or none that is a time.
    struct Bar final
    {
        Work                  work{Work::Rebuild};
        uint32_t              triangles{0u};
        std::optional<double> nanoseconds;
    };

//@@ step 11
    /// One bar as the shader reads it: x the kind (0 none, 1 rebuild, 2 refit, 3 not a time), y the height as a share
    /// of the tallest bar.
    struct ChartBar final
    {
        glm::vec4 value{0.f};
    };

    /// The shader's push constants.
    struct Head final
    {
        uint32_t seeds{0u};    ///< the seeds of this frame
        float    radius{0.f};  ///< the head's radius: the outermost seed's rim
    };

//@@ step 8
private:
//@@ step 10
    FRG::Core::Result<void> MakeHead();
    FRG::Core::Result<void> CreateStructure(VkAccelerationStructureTypeKHR type,
                                            const VkAccelerationStructureGeometryKHR& geometry, uint32_t maxPrimitives,
                                            VkBuildAccelerationStructureFlagsKHR flags, Structure& out);
//@@ step 11
    void RecordBuild(VkCommandBuffer cb, VkAccelerationStructureTypeKHR type,
                     const VkAccelerationStructureGeometryKHR& geometry, uint32_t primitives,
                     VkBuildAccelerationStructureModeKHR mode, const Structure& structure) const;
//@@ step 10
    FRG::Core::Result<void> MakeStructures();
//@@ step 13
    FRG::Core::Result<void> MakeTimer();
//@@ step 11
    FRG::Core::Result<void> MakePicture();
    FRG::Core::Result<void> MakeSet();
    FRG::Core::Result<void> MakePipeline();
//@@ step 13
    FRG::Core::Result<void> ReadLastFrame();
    void WriteChart() const;
//@@ step 8

    // Options.
    uint32_t growth_{80u};

//@@ step 10
    // The head: the points of every seed as the CPU last placed them, and the geometry of the seeds the bottom level
    // holds now.
    std::vector<glm::vec3>                points_;
    std::optional<FRG::Resources::Buffer> vertices_;
    std::optional<FRG::Resources::Buffer> indices_;
    FRG::RayTracing::BlasGeometry         headGeometry_{};
//@@ step 12
    uint32_t                              builtSeeds_{0u};   ///< the seeds of the last build: 0 before the first
//@@ step 10
    Structure                             head_;             ///< a bottom level: every seed
    std::optional<FRG::Resources::Buffer> instances_;        ///< one record, the head where it is
    VkAccelerationStructureGeometryKHR    fieldGeometry_{};
    Structure                             field_;            ///< the top level

//@@ step 13
    // The timer: region 0 the whole frame, region 1 the bottom level's build or refit; read one frame later.
    std::optional<FRG::Profiling::GpuTimer> timer_;
    std::optional<Bar>                      pending_;   ///< the last frame's work, until its time is read
    std::deque<Bar>                         bars_;      ///< the chart, oldest first

//@@ step 11
    std::optional<FRG::Resources::Image>                 picture_;
    std::optional<FRG::Resources::Buffer>                chart_;
    std::optional<FRG::Descriptors::DescriptorSetLayout> setLayout_;
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    VkDescriptorSet                                      set_{VK_NULL_HANDLE};
    std::optional<FRG::Pipelines::Pipeline>              pipeline_;
    FRG::Pipelines::DispatchSize                         groups_{};
//@@ step 8
};

} // namespace Apps
