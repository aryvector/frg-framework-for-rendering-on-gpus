//@@ step 14
// Neon: a row of neon bars over a wet floor of four strips, from glassy to rough, by a ray tracing pipeline. Each
// floor pixel sends --rays rays into the microfacet lobe of its strip and averages what they see, weighted by the BRDF:
// the bars' reflections run down the floor, sharp on the glassy strip and smeared on the rough ones. Every hit record
// is planned per instance, per geometry and per ray type, and each strip's roughness lives in its own hit record.
#pragma once

#include <Framework/App.hpp>
//@@ step 17
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Pipelines/Pipeline.hpp>
//@@ step 16
#include <RayTracing/AsBuild.hpp>
//@@ step 15
#include <RayTracing/HitRecordPlan.hpp>
//@@ step 17
#include <Resources/Buffer.hpp>
#include <Resources/Image.hpp>
//@@ step 14

namespace Apps
{

class Neon final : public FRG::Framework::App
{
public:
    Neon();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;
//@@ step 18

    /// A strip's own data, after the handle in each of its hit records: 8 bytes, as floor.rchit reads them.
    struct StripRecord final
    {
        float roughness{0.f};
        float f0{0.f};
    };
//@@ step 14

private:
//@@ step 16
    FRG::Core::Result<void> BuildScene();
//@@ step 15
    FRG::Core::Result<void> PlanRecords();
//@@ step 17
    FRG::Core::Result<void> MakeResources();
    FRG::Core::Result<void> MakePipeline();
//@@ step 18
    FRG::Core::Result<void> MakeTable();
//@@ step 14

    // Option.
    uint32_t rays_{64u};   ///< rays into the lobe, per floor pixel
//@@ step 15

    std::vector<FRG::RayTracing::InstanceHitRequest> requests_;   ///< one per instance, in instance order
    FRG::RayTracing::HitRecordPlan                   plan_;
//@@ step 16

    std::optional<FRG::RayTracing::AccelerationStructure> floor_, bar_, scene_;
//@@ step 17
    std::optional<FRG::Resources::Image>                  picture_;

    std::optional<FRG::Descriptors::DescriptorSetLayout> setLayout_;
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    VkDescriptorSet                                      set_{VK_NULL_HANDLE};
    std::optional<FRG::Pipelines::Pipeline>              pipeline_;
//@@ step 18

    std::optional<FRG::Resources::Buffer> table_;
    VkStridedDeviceAddressRegionKHR       raygenRegion_{}, missRegion_{}, hitRegion_{}, callableRegion_{};
//@@ step 14
};

} // namespace Apps
//@@ end
