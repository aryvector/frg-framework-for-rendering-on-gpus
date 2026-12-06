// Cornell: a Cornell box lit by a square lamp in its ceiling, drawn six times side by side, once for each term of the
// rendering equation: what is given off, the BRDF, what arrives, the cosine, the lamp's solid angle, and what leaves.
// All six are drawn at four samples a pixel and resolved into the target in one pass.
#pragma once

#include <Framework/App.hpp>
#include <Pipelines/Pipeline.hpp>
#include <Resources/Buffer.hpp>
#include <Resources/Image.hpp>

#include <glm/glm.hpp>

namespace Apps
{

class Cornell final : public FRG::Framework::App
{
public:
    Cornell();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;

    /// One corner of the box's triangles: 40 bytes.
    struct Vertex final
    {
        glm::vec3 position;   ///< in the world
        glm::vec3 normal;     ///< unit length at the corner, into the box for a wall
        glm::vec3 albedo;     ///< the share of each colour the surface reflects
        float     emission;   ///< 1 on the lamp, 0 elsewhere: the shaders scale it by the lamp's radiance
    };

    /// What each view's draw is pushed, as box.vert and terms.frag read it: 80 bytes.
    struct Push final
    {
        glm::mat4 viewProjection;
        uint32_t  term;   ///< which term this view shows, 0 to 5
        uint32_t  pad[3];
    };

    static constexpr uint32_t kViews = 6u;   ///< three across, two down

private:
    FRG::Core::Result<void> MakeBox();
    FRG::Core::Result<void> MakeSamples();
    FRG::Core::Result<void> MakePipeline();

    uint32_t                                indexCount_{0u};
    std::optional<FRG::Resources::Buffer>   vertices_, indices_;
    VkSampleCountFlagBits                   samples_{VK_SAMPLE_COUNT_1_BIT};
    std::optional<FRG::Resources::Image>    colour_, depth_;   ///< four samples a pixel
    std::optional<FRG::Pipelines::Pipeline> terms_;
};

} // namespace Apps
