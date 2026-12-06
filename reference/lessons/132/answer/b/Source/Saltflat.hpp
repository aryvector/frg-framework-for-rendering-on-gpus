//@@ step 15
// Saltflat: a wet salt flat at sundown, high above its world's origin, with five cairns of two stones standing on it.
// A ray tracing pipeline: camera rays colour what they hit; the flat sends a reflection ray, its share by Fresnel, and
// a shadow ray towards the low sun; the cairns' stones send shadow rays too. Two ray types, so every geometry has a
// hit record for each, planned with Lesson 124's PlanHitRecords. Every ray that leaves a surface starts from Lesson
// 129's offset origin: at a height of 3,000, a ray leaving the flat at a grazing angle with a fixed tmin meets the flat
// again (--ray_start tmin shows it).
#pragma once

#include <Framework/App.hpp>
//@@ step 17
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Pipelines/Pipeline.hpp>
//@@ step 16
#include <RayTracing/AsBuild.hpp>
#include <RayTracing/HitRecordPlan.hpp>
#include <Resources/Buffer.hpp>
//@@ step 17
#include <Resources/Image.hpp>
//@@ step 15

namespace Apps
{

class Saltflat final : public FRG::Framework::App
{
public:
    Saltflat();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;
//@@ step 16

private:
    /// One mesh where a build reads it.
    struct Mesh final
    {
        std::optional<FRG::Resources::Buffer> vertices;
        std::optional<FRG::Resources::Buffer> indices;
        uint32_t                              vertexCount{0u};
        uint32_t                              indexCount{0u};
    };
    FRG::Core::Result<void> Upload(const char* name, float lift, float radius, uint32_t slices, uint32_t stacks, Mesh& out);
    FRG::Core::Result<void> Describe(const Mesh& mesh, FRG::RayTracing::BlasGeometry& out) const;

    FRG::Core::Result<void> BuildScene();
//@@ step 17
    FRG::Core::Result<void> MakePicture();
    FRG::Core::Result<void> MakeSet();
    FRG::Core::Result<void> MakePipeline();
    FRG::Core::Result<void> MakeTable();
//@@ step 18

    uint32_t rayStart_{0u};   ///< --ray_start: 0 offset (Lesson 129's offset origin, tmin 0), 1 tmin (the hit point, tmin 0.001)
//@@ step 16

    Mesh floor_;    ///< Common::MakePlane(1): the flat, stretched by its instance
    Mesh stone_;    ///< a cairn's lower stone
    Mesh cap_;      ///< a cairn's upper stone, painted

    std::optional<FRG::RayTracing::AccelerationStructure> flat_;     ///< the bottom level of the flat: one geometry
    std::optional<FRG::RayTracing::AccelerationStructure> cairn_;    ///< the bottom level of a cairn: two geometries
    std::optional<FRG::RayTracing::AccelerationStructure> scene_;    ///< the top level: the flat and five cairns
    FRG::RayTracing::HitRecordPlan                        plan_;        ///< each instance's first hit record
    std::vector<uint32_t>                                 hitGroups_;   ///< a hit group for each hit record
//@@ step 17

    std::optional<FRG::Resources::Image>                 picture_;
    std::optional<FRG::Descriptors::DescriptorSetLayout> setLayout_;
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    VkDescriptorSet                                      set_{VK_NULL_HANDLE};
    std::optional<FRG::Pipelines::Pipeline>              pipeline_;
    std::optional<FRG::Resources::Buffer>                table_;
    VkStridedDeviceAddressRegionKHR raygenRegion_{}, missRegion_{}, hitRegion_{}, callableRegion_{};
//@@ step 15
};

} // namespace Apps
//@@ end
