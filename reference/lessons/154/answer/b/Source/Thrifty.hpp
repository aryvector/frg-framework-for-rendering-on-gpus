//@@ step 15
// Thrifty: App A's courtyard for less. Its G-buffer is drawn by mesh shaders: a task shader tests each patch against
// the view and launches a mesh workgroup only for those it keeps, writing their numbers into a list; a frame later the
// CPU checks that list against its own test, patch by patch. The bounce and its filter are App A's. The light is put
// together by a fragment shader that asks the sun's ray query itself, at a rate each 8 x 8 tile chooses: one shading a
// pixel at the edges and near, one for two or four pixels far away; applied by the GPU where it offers
// VK_KHR_fragment_shading_rate, emulated in the shader where it does not. Beside the view: the rates, and the patches'
// verdicts on a map.
#pragma once

//@@ step 16
#include <Descriptors/DescriptorSetLayout.hpp>
//@@ step 15
#include <Framework/App.hpp>
//@@ step 16
#include <MeshShading/MeshPipeline.hpp>
#include <Pipelines/Compute.hpp>
#include <Pipelines/Pipeline.hpp>
#include <RayTracing/AsBuild.hpp>
#include <Resources/Buffer.hpp>
#include <Resources/Image.hpp>
#include <Shaders/ShaderModule.hpp>

#include <Common/Maths.hpp>
//@@ step 15

namespace Apps
{

class Thrifty final : public FRG::Framework::App
{
public:
    Thrifty();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;
//@@ step 20

    /// Who applies the rates: the GPU if it can (auto), or always the light's fragment shader (emulate).
    enum class Rates
    {
        Auto,
        Emulate,
    };
//@@ step 15

    /// The culling's faults, made on purpose: none, or three the check must find.
    enum class Faults
    {
        None,
        Planted,
    };
//@@ step 16

    /// Every shader's uniform block, std140: App A's 112 bytes, then the view's six planes. 208 bytes.
    struct Scene final
    {
        glm::mat4 viewProjection;   ///< world to clip
        glm::vec4 eye;              ///< the camera's eye; w unused
        glm::vec4 toSun;            ///< the way to the sun, length 1; w unused
        uint32_t  frame;            ///< this frame's index
        uint32_t  samples;          ///< bounce rays a pixel
        uint32_t  view;             ///< the view's side, in pixels
        uint32_t  faults;           ///< 1: the task shader makes the three planted faults
        glm::vec4 planes[6];        ///< left, right, top, bottom, near, far: inside where xyz . p + w >= 0
    };

    /// One patch as the task and mesh shaders read it, std430: 80 bytes.
    struct PatchRecord final
    {
        glm::vec4 corner;   ///< w unused
        glm::vec4 across;   ///< w: quads across
        glm::vec4 down;     ///< w: quads down
        glm::vec4 normal;   ///< w: the surface's number
        glm::vec4 bound;    ///< the bounding sphere: xyz its middle, w its radius
    };
//@@ step 18

    /// One a-trous pass's push constants: App A's.
    struct FilterPass final
    {
        uint32_t iteration;
        uint32_t gap;
    };
//@@ step 15

private:
//@@ step 16
    FRG::Core::Result<void> LoadShaders();
//@@ step 20
    FRG::Core::Result<void> ChooseRates();
//@@ step 16
    FRG::Core::Result<void> BuildScene();
    FRG::Core::Result<void> MakeImages();
    FRG::Core::Result<void> MakeSets();
    FRG::Core::Result<void> MakePipelines();
//@@ step 17
    void                    CheckList(uint32_t frame);
//@@ step 15

//@@ step 20
    Rates    rates_{Rates::Auto};
//@@ step 15
    Faults   faults_{Faults::None};
    uint32_t samples_{2u};
    uint32_t passes_{4u};
    uint32_t view_{0u};
//@@ step 20
    bool     deviceRates_{false};   ///< true: the GPU applies the rate image; false: the fragment shader emulates it
//@@ step 16

    std::optional<FRG::Shaders::ShaderCode> taskCode_, meshCode_;   ///< compiled before the device: their SPIR-V decides a feature

    std::vector<PatchRecord>                              patchRecords_;
    std::optional<FRG::RayTracing::AccelerationStructure> patches_, scene_;
    std::optional<FRG::Resources::Buffer>                 triangles_, patchBuffer_, block_;
//@@ step 17
    std::optional<FRG::Resources::Buffer>                 list_, verdicts_;
    std::array<glm::dvec4, 6>                             planes_{};   ///< the six planes as the shaders get them
//@@ step 16

    std::optional<FRG::Resources::Image> albedo_, position_, normal_, depth_, picture_;
//@@ step 18
    std::optional<FRG::Resources::Image> bounce_, ping_, pong_, lit_;
//@@ step 19
    std::optional<FRG::Resources::Image> rateImage_;
    VkExtent2D                           tiles_{};   ///< the rate image: a texel for each 8 x 8 tile of the view
//@@ step 16

    std::optional<FRG::Descriptors::DescriptorSetLayout> setLayout_;
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    VkDescriptorSet                                      set_{VK_NULL_HANDLE};
    std::optional<FRG::Pipelines::Pipeline>              gbuffer_, panel_;
    FRG::MeshShading::MeshPipelineStages                 stages_{};
    FRG::Pipelines::DispatchSize                         pictureGroups_{};
//@@ step 18
    std::optional<FRG::Descriptors::DescriptorSetLayout> pairLayout_;
    std::array<VkDescriptorSet, 3>                       pairs_{};
    std::optional<FRG::Pipelines::Pipeline>              trace_, filter_, light_;
    FRG::Pipelines::DispatchSize                         viewGroups_{};
//@@ step 19
    std::optional<FRG::Pipelines::Pipeline>              decide_;
    FRG::Pipelines::DispatchSize                         tileGroups_{};
//@@ step 20
    VkPipelineFragmentShadingRateStateCreateInfoKHR      shadingRate_{};
//@@ step 15
};

} // namespace Apps
//@@ end
