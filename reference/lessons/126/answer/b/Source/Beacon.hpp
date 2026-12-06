//@@ step 15
// Beacon: a lamp over hills, and a map of where its light reaches. A compute shader, one invocation a texel of the map,
// finds the ground under the texel with ray queries and asks one more whether the lamp is in sight; each subgroup
// counts its lit texels in one operation, and one lane adds the count to a total, which a bar shows.
#pragma once

#include <Framework/App.hpp>
//@@ step 19
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Pipelines/Compute.hpp>
#include <Pipelines/Pipeline.hpp>
//@@ step 16
#include <RayTracing/AsBuild.hpp>
//@@ step 19
#include <Resources/Buffer.hpp>
#include <Resources/Image.hpp>

#include <glm/glm.hpp>
//@@ step 15

namespace Apps
{

class Beacon final : public FRG::Framework::App
{
public:
    Beacon();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;
//@@ step 19
    FRG::Core::Result<void> Cleanup() override;

    /// The shaders' push constants: 16 bytes.
    struct Push final
    {
        glm::vec3 lamp;    ///< the lamp, in the world
        float     texel;   ///< the side of one texel of the map, in the world
    };
//@@ step 15

private:
    FRG::Core::Result<void> AskSubgroups();
//@@ step 16
    FRG::Core::Result<void> BuildTerrain();
//@@ step 19
    FRG::Core::Result<void> MakeResources();
    FRG::Core::Result<void> MakePipelines();
//@@ step 15

    // Options.
    float lampX_{-0.1f};
    float lampZ_{0.15f};
    float lampHeight_{0.75f};

    uint32_t lanes_{0u};   ///< the subgroup size the device reports
//@@ step 16

    std::optional<FRG::RayTracing::AccelerationStructure> ground_, scene_;
//@@ step 19
    std::optional<FRG::Resources::Image>                  picture_;
    std::optional<FRG::Resources::Buffer>                 lit_;   ///< the count of lit texels

    std::optional<FRG::Descriptors::DescriptorSetLayout> setLayout_;
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    VkDescriptorSet                                      set_{VK_NULL_HANDLE};
    std::optional<FRG::Pipelines::Pipeline>              map_, bar_;
    FRG::Pipelines::DispatchSize                         mapGroups_{}, barGroups_{};
//@@ step 15
};

} // namespace Apps
//@@ end
