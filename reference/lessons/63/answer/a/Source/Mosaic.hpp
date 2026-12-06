//@@ step 9
// Mosaic: three circles laid as a mosaic. Each tile is one workgroup; a ballot counts which of its invocations hit each
// circle, and the tile is coloured by the counts.
#pragma once

#include <Framework/App.hpp>
//@@ step 12
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Pipelines/Compute.hpp>
#include <Pipelines/Pipeline.hpp>
#include <Resources/Image.hpp>

#include <glm/glm.hpp>
//@@ step 9

namespace Apps
{

class Mosaic final : public FRG::Framework::App
{
public:
    Mosaic();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;
//@@ step 12

    /// One circle as the shader's push block holds it: std430 steps an array of this struct 16 bytes at a time.
    struct Circle final
    {
        glm::vec2 centre;    ///< in pixels of the target
        float     radius;    ///< in pixels
        float     padding;   ///< the shader's struct is 12 bytes, aligned to 8: 16 a step
    };
    /// The push constants: the three circles, 48 bytes.
    struct Circles final
    {
        Circle circle[3];
    };
//@@ step 9

private:
    FRG::Core::Result<void> CheckSubgroups();
//@@ step 12
    FRG::Core::Result<void> MakeMosaic();
    FRG::Core::Result<void> MakePipeline();
//@@ step 13
    Circles CirclesFor(uint64_t frameIndex) const;

    // Options.
    float radius_{150.f};
    float spread_{80.f};
    float spin_{20.f};
//@@ step 12

    std::optional<FRG::Resources::Image>                mosaic_;
    std::optional<FRG::Descriptors::DescriptorSetLayout> setLayout_;
    std::optional<FRG::Pipelines::Pipeline>              pipeline_;
    FRG::Pipelines::DispatchSize                         groups_{};
//@@ step 9
};

} // namespace Apps
//@@ end
