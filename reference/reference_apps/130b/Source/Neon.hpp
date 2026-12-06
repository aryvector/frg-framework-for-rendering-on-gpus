// Neon: a row of neon bars over a wet floor of four strips, from glassy to rough, by a ray tracing pipeline. Each
// floor pixel sends --rays rays into the microfacet lobe of its strip and averages what they see, weighted by the BRDF:
// the bars' reflections run down the floor, sharp on the glassy strip and smeared on the rough ones. Every hit record
// is planned per instance, per geometry and per ray type, and each strip's roughness lives in its own hit record.
#pragma once

#include <Framework/App.hpp>
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Pipelines/Pipeline.hpp>
#include <RayTracing/AsBuild.hpp>
#include <RayTracing/HitRecordPlan.hpp>
#include <Resources/Buffer.hpp>
#include <Resources/Image.hpp>

namespace Apps
{

class Neon final : public FRG::Framework::App
{
public:
    Neon();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;

    /// A strip's own data, after the handle in each of its hit records: 8 bytes, as floor.rchit reads them.
    struct StripRecord final
    {
        float roughness{0.f};
        float f0{0.f};
    };

private:
    FRG::Core::Result<void> BuildScene();
    FRG::Core::Result<void> PlanRecords();
    FRG::Core::Result<void> MakeResources();
    FRG::Core::Result<void> MakePipeline();
    FRG::Core::Result<void> MakeTable();

    // Option.
    uint32_t rays_{64u};   ///< rays into the lobe, per floor pixel

    std::vector<FRG::RayTracing::InstanceHitRequest> requests_;   ///< one per instance, in instance order
    FRG::RayTracing::HitRecordPlan                   plan_;

    std::optional<FRG::RayTracing::AccelerationStructure> floor_, bar_, scene_;
    std::optional<FRG::Resources::Image>                  picture_;

    std::optional<FRG::Descriptors::DescriptorSetLayout> setLayout_;
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    VkDescriptorSet                                      set_{VK_NULL_HANDLE};
    std::optional<FRG::Pipelines::Pipeline>              pipeline_;

    std::optional<FRG::Resources::Buffer> table_;
    VkStridedDeviceAddressRegionKHR       raygenRegion_{}, missRegion_{}, hitRegion_{}, callableRegion_{};
};

} // namespace Apps
