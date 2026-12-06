//@@ step 7
// Harbour: boats culled to a lighthouse's beam on the GPU, and the survivors checked on the CPU against a reference
// worked out apart, in double, with the band where float arithmetic may decide either way.
#pragma once

#include <Framework/App.hpp>
//@@ step 8
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Pipelines/Pipeline.hpp>
#include <Resources/Buffer.hpp>

#include <glm/glm.hpp>
//@@ step 7

namespace Apps
{

class Harbour final : public FRG::Framework::App
{
public:
    Harbour();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;

    /// What --faults asks the culling to get wrong on purpose.
    enum class Faults : uint32_t { None, Planted };
//@@ step 8

    /// One boat, as the shaders' struct (std430): 16 bytes.
    struct Boat final
    {
        glm::vec3 centre;
        float     radius;
    };
    /// What the culling and the sea are pushed: the beam's six planes, and the faults: 100 bytes.
    struct Beam final
    {
        std::array<glm::vec4, 6> planes;   ///< xyz the normal, pointing in, length 1; w the distance
        uint32_t                 faults;
    };
//@@ step 10
    /// What the reference says a boat's culling must give.
    enum class Should { Keep, Cull, Either };
//@@ step 9
    /// What the check found for a boat, as the boats' shader reads it.
    enum class Verdict : uint32_t { Unchecked, Kept, Culled, Either, Missing, Extra, Twice };
//@@ step 7

private:
//@@ step 8
    FRG::Core::Result<void> MakeScene();
    FRG::Core::Result<void> MakeCulling();
//@@ step 9
    FRG::Core::Result<void> MakeMap();
//@@ step 10
    FRG::Core::Result<void> Check();
//@@ step 7

    Faults faults_{Faults::None};
//@@ step 8

    std::vector<Boat> boats_;
    Beam              beam_{};

    std::optional<FRG::Resources::Buffer>                boatBuffer_;
//@@ step 9
    std::optional<FRG::Resources::Buffer>                verdicts_;   // one uint a boat, written by the check
//@@ step 8
    std::optional<FRG::Resources::Buffer>                list_;       // the count, then the survivors' numbers
    std::optional<FRG::Descriptors::DescriptorSetLayout> layout_;
    std::optional<FRG::Descriptors::DescriptorAllocator> sets_;
    VkDescriptorSet                                      set_{VK_NULL_HANDLE};
    std::optional<FRG::Pipelines::Pipeline>              cull_;
//@@ step 9
    std::optional<FRG::Pipelines::Pipeline>              sea_;
    std::optional<FRG::Pipelines::Pipeline>              boatsPipeline_;
//@@ step 10

    std::string said_;   // the check's last summary, logged when it changes
//@@ step 7
};

} // namespace Apps
//@@ end
