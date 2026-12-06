//@@ step 7
#include "Harbour.hpp"

#include <Common/Colour.hpp>
//@@ step 8
#include <Common/CpuRandom.hpp>
#include <Common/Maths.hpp>
//@@ step 10
#include <Core/Log.hpp>
//@@ step 7
#include <Framework/Steps.hpp>
//@@ step 8
#include <Pipelines/GraphicsPipelineBuilder.hpp>
//@@ step 7
#include <Resources/Image.hpp>
//@@ step 8
#include <Sync/Sync.hpp>
//@@ step 7

using namespace FRG;
using namespace FRG::Core;
using namespace FRG::Framework;

namespace Apps
{

namespace
{
//@@ step 8
constexpr uint32_t  kBoats = 200u;            // boats 0 to 9 placed by hand, the rest from the seed
constexpr uint32_t  kRoom  = 2u * kBoats;     // the list's slots
//@@ step 7
constexpr uint32_t  kNight = 0x0A1628u;
//@@ step 8
constexpr glm::vec3 kLamp{0.f, 4.f, 34.f};    // the lighthouse's lamp: the camera
static_assert(sizeof(Harbour::Boat) == 16u, "the shaders' Boat is 16 bytes");
static_assert(sizeof(Harbour::Beam) == 100u, "the push block is six vec4 and a uint");

// The harbour (given in the README): ten boats by hand, then the rest from the seed.
std::vector<Harbour::Boat> MakeBoats(const std::array<glm::vec4, 6>& planes)
{
    std::vector<Harbour::Boat> boats{
        {{-27.f, 0.f, 0.f}, 0.f},     // 0: touching the beam's left side; its radius is worked out below
        {{0.f, 4.f, 33.4f}, 0.3f},    // 1: a moth at the lamp, nearer than the near plane
        {{6.f, 30.f, 4.f}, 1.5f},     // 2: a kite high above the beam
        {{34.f, 0.f, -10.f}, 1.f},    // 3: across the right side, its centre outside
        {{0.f, 0.f, -32.f}, 1.f},     // 4: beyond the far plane
        {{0.f, 0.f, 38.f}, 1.f},      // 5: behind the lamp
        {{-19.1f, 0.f, 10.f}, 1.f},   // 6: its sphere just inside the left side; --faults planted leaves it out
        {{-36.f, 0.f, 20.f}, 1.f},    // 7: far outside the left side; --faults planted keeps it
        {{0.f, 0.f, 0.f}, 1.2f},      // 8: in the middle of the beam; --faults planted keeps it twice
        {{-6.f, 0.f, -8.f}, 1.f},     // 9: in the beam
    };
    // Boat 0's sphere touches the left plane: its radius is how far outside it the centre is, worked out in double.
    const glm::vec4& left = planes[0];
    const glm::vec3& c    = boats[0].centre;
    boats[0].radius = static_cast<float>(-(double(left.x) * c.x + double(left.y) * c.y + double(left.z) * c.z +
                                           double(left.w)));
    Common::CpuRandom random(112u);
    while (boats.size() < kBoats)
    {
        const float x = random.Range(-38.f, 38.f);
        const float z = random.Range(-38.f, 38.f);
        boats.push_back({{x, 0.f, z}, random.Range(0.5f, 1.3f)});
    }
    return boats;
}

// One plane of the beam's volume, from one of the volume's inequalities (Lesson 85, Step 5): a row of the matrix
// added to row 3 or taken from it, scaled so that its normal has length 1.
glm::vec4 Plane(const glm::vec4& row)
{
    return row / glm::length(glm::vec3(row));
}
//@@ step 10 until 11

// The reference: Lesson 85's test worked out in double from the same planes and boats.
Harbour::Should Reference(const Harbour::Boat& b, const std::array<glm::vec4, 6>& planes)
{
    for (const glm::vec4& q : planes)
    {
        const double margin = double(q.x) * b.centre.x + double(q.y) * b.centre.y + double(q.z) * b.centre.z +
                              double(q.w) + double(b.radius);
        if (margin < 0.0)
            return Harbour::Should::Cull;   // wholly outside this plane
    }
    return Harbour::Should::Keep;
}
//@@ step 11

// The reference: Lesson 85's test worked out in double from the same planes and boats, and the band where the GPU's
// float arithmetic may decide either way. The shader's sum has five terms, three of them products. Each operation is
// correctly rounded, up or down as the GPU chooses (the shader declares no rounding mode): off by less than one ULP,
// at most 2 u of its result, u = 2^-24. Three products and four sums, in any order: at most 10 u times the sum of the
// terms' sizes.
Harbour::Should Reference(const Harbour::Boat& b, const std::array<glm::vec4, 6>& planes)
{
    constexpr double u = 1.0 / 16777216.0;
    bool inside = true;
    for (const glm::vec4& q : planes)
    {
        const double terms[5] = {double(q.x) * b.centre.x, double(q.y) * b.centre.y, double(q.z) * b.centre.z,
                                 double(q.w), double(b.radius)};
        double margin = 0.0, size = 0.0;
        for (double t : terms)
        {
            margin += t;
            size += std::fabs(t);
        }
        const double bound = 10.0 * u * size;
        if (margin < -bound)
            return Harbour::Should::Cull;   // wholly outside this plane, whatever the rounding
        if (margin <= bound)
            inside = false;                 // too near this plane for the rounding to decide
    }
    return inside ? Harbour::Should::Keep : Harbour::Should::Either;
}
//@@ step 7
} // namespace

Harbour::Harbour() : App("Harbour", "Boats culled to a lighthouse's beam on the GPU, and the survivors checked on the CPU")
{
    AddChoiceOption("faults", "Faults the culling makes on purpose: planted (boat 6 left out, 7 kept, 8 kept twice)",
                    ChoiceTable<Faults>{{"none", Faults::None}, {"planted", Faults::Planted}}, faults_, "none");
}

Result<void> Harbour::Setup()
{
    return RunSteps("Setup", {
        {"device", [&] {
             Devices::DeviceFeatureSet features;
             features.GraphicsOperations().ComputeOperations();
             return CreateDevice(std::move(features));
         }},
//@@ step 8
        {"scene", [&] { return MakeScene(); }},
        {"culling", [&] { return MakeCulling(); }},
//@@ step 9
        {"map", [&] { return MakeMap(); }},
//@@ step 7
    });
}
//@@ step 8

Result<void> Harbour::MakeScene()
{
    // The beam: the lamp's camera, its own aspect 1.6, looking north along -z. Its six planes (Lesson 85, Step 5).
    const glm::mat4 camera = Common::Perspective(glm::radians(50.f), 1.6f, 1.f, 64.f) *
                             Common::LookAt(kLamp, kLamp + glm::vec3(0.f, 0.f, -1.f));
    const glm::mat4 rows = glm::transpose(camera);
    beam_.planes = {Plane(rows[3] + rows[0]), Plane(rows[3] - rows[0]), Plane(rows[3] + rows[1]),
                    Plane(rows[3] - rows[1]), Plane(rows[2]),           Plane(rows[3] - rows[2])};
    beam_.faults = static_cast<uint32_t>(faults_);
    boats_ = MakeBoats(beam_.planes);

    if (auto made = Resources::HostBuffer(Device(), Allocator(), std::span<const Boat>(boats_),
                                          VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, "boats")
                        .MoveInto(boatBuffer_);
        !made)
        return made;
    // The list: the count and three words of padding, then a slot for each survivor.
    const std::vector<uint32_t> empty(4u + kRoom, 0u);
    return Resources::HostBuffer(Device(), Allocator(), std::span<const uint32_t>(empty),
                                 VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT, "list")
        .MoveInto(list_);
}

Result<void> Harbour::MakeCulling()
{
    const VkShaderStageFlags stages = VK_SHADER_STAGE_COMPUTE_BIT | VK_SHADER_STAGE_VERTEX_BIT;
    if (auto made = Descriptors::DescriptorSetLayoutBuilder()
                        .AddBinding(0, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, stages)
                        .AddBinding(1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, stages)
                        .AddBinding(2, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, stages)
                        .Build(Device())
                        .MoveInto(layout_);
        !made)
        return made;
    if (auto made = Descriptors::DescriptorAllocatorBuilder()
                        .SetSetsPerPool(1)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 3)
                        .Build(Device())
                        .MoveInto(sets_);
        !made)
        return made;
    if (auto made = sets_->Allocate(*layout_).MoveInto(set_); !made)
        return made;
    // Binding 1, the verdicts, is the map's (Step 9).
    Descriptors::DescriptorWriter()
        .WriteBuffer(0, boatBuffer_->Handle(), 0, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .WriteBuffer(2, list_->Handle(), 0, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .Update(Device(), set_);
    return Pipelines::ComputePipelineBuilder()
        .SetShader(ShaderPath("Shaders/cull.comp"))
        .AddDescriptorSetLayout(*layout_)
        .AddPushConstantRange(VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof(Beam))
        .SetDebugName("cull")
        .Build(Device())
        .MoveInto(cull_);
}
//@@ step 9

Result<void> Harbour::MakeMap()
{
    // A verdict for each boat, all unchecked until the check has read a list back.
    const std::vector<uint32_t> unchecked(kBoats, static_cast<uint32_t>(Verdict::Unchecked));
    if (auto made = Resources::HostBuffer(Device(), Allocator(), std::span<const uint32_t>(unchecked),
                                          VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, "verdicts")
                        .MoveInto(verdicts_);
        !made)
        return made;
    Descriptors::DescriptorWriter()
        .WriteBuffer(1, verdicts_->Handle(), 0, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .Update(Device(), set_);
    if (auto made = Pipelines::GraphicsPipelineBuilder()
                        .AddShader(ShaderPath("Shaders/sea.vert"))
                        .AddShader(ShaderPath("Shaders/sea.frag"))
                        .SetCullMode(Pipelines::CullMode::None)
                        .SetColorFormat(TargetFormat())
                        .AddPushConstantRange(VK_SHADER_STAGE_FRAGMENT_BIT, 0u, sizeof(Beam))
                        .SetDebugName("sea")
                        .Build(Device())
                        .MoveInto(sea_);
        !made)
        return made;
    return Pipelines::GraphicsPipelineBuilder()
        .AddShader(ShaderPath("Shaders/boat.vert"))
        .AddShader(ShaderPath("Shaders/boat.frag"))
        .SetCullMode(Pipelines::CullMode::None)
        .SetColorFormat(TargetFormat())
        .AddDescriptorSetLayout(*layout_)
        .SetDebugName("boats")
        .Build(Device())
        .MoveInto(boatsPipeline_);
}
//@@ step 10

// The check: the list the frame before left, read back, each boat's appearances counted, and compared with the
// reference. A count has no order: the GPU's slots are its own.
Result<void> Harbour::Check()
{
    if (auto read = list_->Invalidate(); !read)
        return read;
    const auto* words = static_cast<const uint32_t*>(list_->MappedData());
    const uint32_t count = words[0];
    std::vector<uint32_t> times(kBoats, 0u);
    uint32_t strays = 0u;
    for (uint32_t slot = 0; slot < std::min(count, kRoom); ++slot)
    {
        const uint32_t boat = words[4u + slot];
        if (boat < kBoats)
            ++times[boat];
        else
            ++strays;
    }

    std::vector<uint32_t> verdicts(kBoats);
    uint32_t keep = 0u, either = 0u, cull = 0u;
    std::string faults;
    for (uint32_t i = 0; i < kBoats; ++i)
    {
        const Should should = Reference(boats_[i], beam_.planes);
        keep += should == Should::Keep;
        either += should == Should::Either;
        cull += should == Should::Cull;
        Verdict v;
        if (times[i] > 1u)
            v = Verdict::Twice;
        else if (should == Should::Either)
            v = Verdict::Either;
        else if (should == Should::Keep)
            v = times[i] == 1u ? Verdict::Kept : Verdict::Missing;
        else
            v = times[i] == 0u ? Verdict::Culled : Verdict::Extra;
        verdicts[i] = static_cast<uint32_t>(v);
        if (v == Verdict::Missing)
            faults += "; boat " + std::to_string(i) + " missing";
        else if (v == Verdict::Extra)
            faults += "; boat " + std::to_string(i) + " kept though culled";
        else if (v == Verdict::Twice)
            faults += "; boat " + std::to_string(i) + " kept " + std::to_string(times[i]) + " times";
    }
    if (auto written = verdicts_->Write(std::as_bytes(std::span(verdicts))); !written)
        return written;
    if (auto flushed = verdicts_->Flush(); !flushed)
        return flushed;

    std::string said = "the GPU kept " + std::to_string(count) + "; the reference: " + std::to_string(keep) +
                       " to keep, " + std::to_string(either) + " either way, " + std::to_string(cull) + " to cull";
    if (count > kRoom)
        said += "; the count is past the list's " + std::to_string(kRoom) + " slots";
    if (strays > 0u)
        said += "; " + std::to_string(strays) + " slots name no boat";
    said += faults.empty() ? "; no faults" : faults;
    if (said != said_)   // said when it changes, not every frame
        LogInfo() << LogCategory() << said << End();
    said_ = std::move(said);
    return Ok();
}
//@@ step 7

Result<void> Harbour::ExecuteIteration(Frame& frame)
{
//@@ step 10
    if (frame.Index() > 0u)
        if (auto checked = Check(); !checked)
            return checked;

//@@ step 7
    const VkCommandBuffer cb = frame.CommandBuffer();
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cb, &begin);
//@@ step 8

    // The culling: the count set to 0, then one invocation a boat, each survivor taking the next slot.
    vkCmdFillBuffer(cb, list_->Handle(), 0u, sizeof(uint32_t), 0u);
    Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_ALL_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT,
                              VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                              VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
    cull_->Bind(cb);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, cull_->Layout(), 0, 1, &set_, 0, nullptr);
    vkCmdPushConstants(cb, cull_->Layout(), VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof(beam_), &beam_);
    vkCmdDispatch(cb, (kBoats + 63u) / 64u, 1u, 1u);
    // The list is read by the CPU, a frame on: the first link of a read-back's chain.
    Resources::RecordHostReadBarrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
//@@ step 7

//@@ step 7 until 9
    // The map: for now, the night sea alone.
//@@ step 9
    // The map: the sea and the beam, then every boat in the colour of its verdict.
//@@ step 7
    const VkImage target = frame.Target().Image();
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
    VkRenderingAttachmentInfo colour{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
    colour.imageView   = frame.Target().View();
    colour.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    colour.loadOp      = VK_ATTACHMENT_LOAD_OP_CLEAR;
    colour.storeOp     = VK_ATTACHMENT_STORE_OP_STORE;
    colour.clearValue  = Common::Colour::FromHex(kNight).AsClearValue();
    VkRenderingInfo rendering{VK_STRUCTURE_TYPE_RENDERING_INFO};
    rendering.renderArea           = frame.Target().Area();
    rendering.layerCount           = 1u;
    rendering.colorAttachmentCount = 1u;
    rendering.pColorAttachments    = &colour;
    vkCmdBeginRendering(cb, &rendering);
//@@ step 9
    frame.SetViewportAndScissor(cb);
    sea_->Bind(cb);
    vkCmdPushConstants(cb, sea_->Layout(), VK_SHADER_STAGE_FRAGMENT_BIT, 0u, sizeof(beam_), &beam_);
    vkCmdDraw(cb, 3u, 1u, 0u, 0u);
    boatsPipeline_->Bind(cb);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, boatsPipeline_->Layout(), 0, 1, &set_, 0, nullptr);
    vkCmdDraw(cb, 6u, kBoats, 0u, 0u);
//@@ step 7
    vkCmdEndRendering(cb);
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                               frame.Target().FinalLayout());
    vkEndCommandBuffer(cb);
    return frame.Submit(cb);
}

} // namespace Apps
//@@ end
