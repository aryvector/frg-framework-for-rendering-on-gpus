//@@ step 12
#include "Telescope.hpp"

#include <Common/Colour.hpp>
//@@ step 13
#include <Common/CpuRandom.hpp>
//@@ step 14
#include <Common/Vertices.hpp>
//@@ step 15
#include <Core/Log.hpp>
//@@ step 12
#include <Framework/Steps.hpp>
//@@ step 16
#include <GpuDriven/DrawGeneration.hpp>
//@@ step 13
#include <Pipelines/GraphicsPipelineBuilder.hpp>
//@@ step 12
#include <Resources/Image.hpp>
//@@ step 14
#include <Sync/Sync.hpp>
//@@ step 12

using namespace FRG;
using namespace FRG::Core;
using namespace FRG::Framework;

namespace Apps
{

namespace
{
//@@ step 12 until 16
constexpr uint32_t kNight = 0x070B1Au;
//@@ step 16
constexpr uint32_t kNight = 0x070B1Au, kPanel = 0x0F172Au;
constexpr uint32_t kNoAnswer = 0x475569u, kRight = 0x4ADE80u, kWrong = 0xEF4444u;
constexpr uint32_t kExpectedBar = 0x334155u, kMeasuredBar = 0x38BDF8u;
//@@ step 13
constexpr Telescope::View kView{{256.f, 192.f}, 150.f, 0u};   // the telescope's view, in the sky's pixels
//@@ step 14
constexpr std::array<uint32_t, Telescope::kMeshes> kPoints{4u, 5u, 6u, 8u};
constexpr std::array<uint32_t, Telescope::kMeshes> kColours{0x93C5FDu, 0xFDE68Au, 0xFCA5A5u, 0xF8FAFCu};
//@@ step 15
// The three statistics the query asks for, in the order of their bits.
constexpr VkQueryPipelineStatisticFlags kStatistics = VK_QUERY_PIPELINE_STATISTIC_INPUT_ASSEMBLY_VERTICES_BIT |
                                                      VK_QUERY_PIPELINE_STATISTIC_INPUT_ASSEMBLY_PRIMITIVES_BIT |
                                                      VK_QUERY_PIPELINE_STATISTIC_VERTEX_SHADER_INVOCATIONS_BIT;
constexpr std::array<VkQueryPipelineStatisticFlagBits, 3> kAudited{
    VK_QUERY_PIPELINE_STATISTIC_INPUT_ASSEMBLY_VERTICES_BIT, VK_QUERY_PIPELINE_STATISTIC_INPUT_ASSEMBLY_PRIMITIVES_BIT,
    VK_QUERY_PIPELINE_STATISTIC_VERTEX_SHADER_INVOCATIONS_BIT};
//@@ step 13
static_assert(sizeof(Telescope::Star) == 16u, "the shaders' Star is 16 bytes");
static_assert(sizeof(Telescope::Draws) == 16u + 4u * 16u + 4u * Telescope::kStars, "the shaders' Draws block");
static_assert(sizeof(Telescope::View) == 16u, "the push block is 16 bytes");
//@@ step 16

// Mesh m's place in the pool: a star of kPoints[m] points, a fan of two triangles a point, after the meshes before it.
GpuDriven::MeshRange RangeOf(uint32_t m)
{
    GpuDriven::MeshRange range{0u, 6u * kPoints[m]};
    for (uint32_t k = 0; k < m; ++k)
        range.firstVertex += 6u * kPoints[k];
    return range;
}

// The telescope's test, the same on both sides: a star is kept when its circle touches the view's.
bool InView(const Telescope::Star& s)
{
    return glm::distance(s.centre, kView.centre) <= kView.radius + s.radius;
}

VkClearRect Rect(int32_t x, int32_t y, uint32_t w, uint32_t h) { return {{{x, y}, {w, h}}, 0u, 1u}; }
//@@ step 12
} // namespace

Telescope::Telescope()
    : App("Telescope", "Stars drawn by commands made on the GPU, and an audit of the draws from a statistics query")
{
}

Result<void> Telescope::Setup()
{
    return RunSteps("Setup", {
        {"device", [&] {
             Devices::DeviceFeatureSet features;
             features.GraphicsOperations()
                 .ComputeOperations()
                 .Require(&VkPhysicalDeviceFeatures::multiDrawIndirect)
                 .Require(&VkPhysicalDeviceFeatures::drawIndirectFirstInstance)
                 .Require(&VkPhysicalDeviceFeatures::pipelineStatisticsQuery);
             return CreateDevice(std::move(features));
         }},
//@@ step 13
        {"stars", [&] { return MakeStars(); }},
        {"generator", [&] { return MakeGenerator(); }},
//@@ step 14
        {"pictures", [&] { return MakePictures(); }},
//@@ step 15
        {"queries", [&] { return MakeQueries(); }},
//@@ step 12
    });
}
//@@ step 13

Result<void> Telescope::MakeStars()
{
    // The sky (given in the README): a star in each cell of a 16 x 12 grid of 32-pixel cells, from the seed; five
    // cells by hand.
    Common::CpuRandom random(112u);
    for (uint32_t i = 0; i < kStars; ++i)
    {
        const float column = static_cast<float>(i % 16u), row = static_cast<float>(i / 16u);
        const float x = 16.f + 32.f * column + random.Range(-4.f, 4.f);
        const float y = 16.f + 32.f * row + random.Range(-4.f, 4.f);
        const float radius = random.Range(7.f, 12.f);
        stars_.push_back({{x, y}, radius, random.Below(kMeshes)});
    }
    stars_[5u * 16u + 7u] = {{240.f, 176.f}, 12.f, 0u};   // in the middle of the view, one of each mesh
    stars_[5u * 16u + 8u] = {{272.f, 176.f}, 12.f, 1u};
    stars_[6u * 16u + 7u] = {{240.f, 208.f}, 12.f, 2u};
    stars_[6u * 16u + 8u] = {{272.f, 208.f}, 12.f, 3u};
    stars_[0u]            = {{16.f, 16.f}, 12.f, 3u};     // in the corner, outside the view
//@@ step 16

    // What the sky's draws should do: Lesson 93's reference from the stars the CPU keeps, each command's vertices
    // times its instances, a triangle every three vertices, and a vertex shader run at least once a vertex.
    std::vector<uint32_t> visible, meshOfStar;
    for (uint32_t i = 0; i < kStars; ++i)
    {
        meshOfStar.push_back(stars_[i].mesh);
        if (InView(stars_[i]))
            visible.push_back(i);
    }
    std::vector<GpuDriven::MeshRange> meshes;
    for (uint32_t m = 0; m < kMeshes; ++m)
        meshes.push_back(RangeOf(m));
    const GpuDriven::GeneratedDraws reference =
        GpuDriven::GenerateInstancedDraws(visible, meshOfStar, meshes, GpuDriven::EmptyMeshes::KeepSlot);
    uint64_t vertices = 0u;
    for (const VkDrawIndirectCommand& c : reference.commands)
        vertices += uint64_t(c.vertexCount) * c.instanceCount;
    expected_ = {vertices, vertices / 3u, vertices};
    LogInfo() << LogCategory() << visible.size() << " stars in view; expected: " << expected_[0] << " vertices, "
              << expected_[1] << " triangles, at least " << expected_[2] << " vertex shader invocations" << End();
//@@ step 13

    return Resources::HostBuffer(Device(), Allocator(), std::span<const Star>(stars_),
                                 VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, "stars")
        .MoveInto(starBuffer_);
}

Result<void> Telescope::MakeGenerator()
{
    for (uint32_t d = 0; d < 2u; ++d)
    {
        const Draws none{};
        if (auto made = Resources::HostBuffer(Device(), Allocator(), std::as_bytes(std::span(&none, 1u)),
                                              VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT,
                                              d == 0u ? "sky draws" : "planted draws")
                            .MoveInto(draws_[d]);
            !made)
            return made;
    }
    const VkShaderStageFlags stages = VK_SHADER_STAGE_COMPUTE_BIT | VK_SHADER_STAGE_VERTEX_BIT;
    if (auto made = Descriptors::DescriptorSetLayoutBuilder()
                        .AddBinding(0, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, stages)
                        .AddBinding(1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, stages)
                        .Build(Device())
                        .MoveInto(layout_);
        !made)
        return made;
    if (auto made = Descriptors::DescriptorAllocatorBuilder()
                        .SetSetsPerPool(2)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 2)
                        .Build(Device())
                        .MoveInto(sets_);
        !made)
        return made;
    for (uint32_t d = 0; d < 2u; ++d)
    {
        if (auto made = sets_->Allocate(*layout_).MoveInto(drawSets_[d]); !made)
            return made;
        Descriptors::DescriptorWriter()
            .WriteBuffer(0, starBuffer_->Handle(), 0, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
            .WriteBuffer(1, draws_[d]->Handle(), 0, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
            .Update(Device(), drawSets_[d]);
    }
    return Pipelines::ComputePipelineBuilder()
        .SetShader(ShaderPath("Shaders/generate.comp"))
        .AddDescriptorSetLayout(*layout_)
        .AddPushConstantRange(VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof(View))
        .SetDebugName("generator")
        .Build(Device())
        .MoveInto(generator_);
}
//@@ step 14

Result<void> Telescope::MakePictures()
{
    // Each star a fan about (0, 0): its points on the unit circle, the corners between them at 0.45, the first point
    // straight up (y is down).
    std::vector<Common::Vertex2DColour> pool;
    for (uint32_t m = 0; m < kMeshes; ++m)
    {
        const glm::vec3 colour = Common::Colour::FromHex(kColours[m]).AsVec3();
        const auto corner = [&](uint32_t k) {
            const float a = 3.14159265f * static_cast<float>(k) / static_cast<float>(kPoints[m]);
            const float r = k % 2u == 0u ? 1.f : 0.45f;
            return glm::vec2(r * std::sin(a), -r * std::cos(a));
        };
        for (uint32_t k = 0; k < 2u * kPoints[m]; ++k)
        {
            pool.push_back({{0.f, 0.f}, colour});
            pool.push_back({corner(k), colour});
            pool.push_back({corner(k + 1u), colour});
        }
    }
    if (auto made = Resources::HostBuffer(Device(), Allocator(), std::span<const Common::Vertex2DColour>(pool),
                                          VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, "pool")
                        .MoveInto(pool_);
        !made)
        return made;

    if (auto made = Pipelines::GraphicsPipelineBuilder()
                        .AddShader(ShaderPath("Shaders/sky.vert"))
                        .AddShader(ShaderPath("Shaders/sky.frag"))
                        .SetCullMode(Pipelines::CullMode::None)
                        .SetColorFormat(TargetFormat())
                        .AddPushConstantRange(VK_SHADER_STAGE_FRAGMENT_BIT, 0u, sizeof(View))
                        .SetDebugName("sky")
                        .Build(Device())
                        .MoveInto(sky_);
        !made)
        return made;
    const Common::VertexLayout layout = Common::Vertex2DColour::Layout();
    Pipelines::GraphicsPipelineBuilder builder;
    builder.AddShader(ShaderPath("Shaders/star.vert"))
        .AddShader(ShaderPath("Shaders/star.frag"))
        .AddVertexBinding(0u, layout.stride);
    for (const auto& a : layout.attributes)
        builder.AddVertexAttribute(a.location, 0u, a.format, a.offset);
    return builder.SetCullMode(Pipelines::CullMode::None)
        .SetColorFormat(TargetFormat())
        .AddDescriptorSetLayout(*layout_)
        .SetDebugName("stars")
        .Build(Device())
        .MoveInto(starsPipeline_);
}
//@@ step 15

Result<void> Telescope::MakeQueries()
{
    // Two statistics queries: the sky's draws, and the planted pass's.
    return Profiling::QueryPool::CreateStatistics(Device(), 2u, kStatistics).MoveInto(queries_);
}

// The statistics the frame before counted, each query's three values found by its bit.
Result<void> Telescope::ReadStatistics()
{
    auto read = queries_->Read();
    if (!read)
        return read.GetError();
    std::string said;
    for (uint32_t q = 0; q < 2u; ++q)
    {
        measured_[q].reset();
        const std::optional<std::vector<uint64_t>>& values = (*read)[q];
        if (!values)
            continue;   // not available: no answer, not 0
        std::vector<uint64_t> m;
        for (VkQueryPipelineStatisticFlagBits bit : kAudited)
            m.push_back((*values)[*Profiling::StatisticIndex(kStatistics, bit)]);
        said += std::string(q == 0u ? "the sky: " : "; planted: ") + std::to_string(m[0]) + " vertices, " +
                std::to_string(m[1]) + " triangles, " + std::to_string(m[2]) + " vertex shader invocations";
        measured_[q] = std::move(m);
    }
    if (said != said_)
        LogInfo() << LogCategory() << (said.empty() ? std::string("no statistics yet") : said) << End();
    said_ = std::move(said);
    return Ok();
}
//@@ step 16

// The audit: for each query, a lamp and two bars a statistic, the sky's on the left, the planted pass's beside it.
// Vertices and triangles must be what the CPU says; the vertex shader must have run at least once a vertex.
void Telescope::RecordPanel(VkCommandBuffer cb) const
{
    VkClearAttachment paint{VK_IMAGE_ASPECT_COLOR_BIT, 0u, Common::Colour::FromHex(kPanel).AsClearValue()};
    const VkClearRect panel = Rect(0, 384, 512u, 128u);
    vkCmdClearAttachments(cb, 1u, &paint, 1u, &panel);
    for (uint32_t q = 0; q < 2u; ++q)
        for (uint32_t k = 0; k < 3u; ++k)
        {
            const int32_t x = 192 * static_cast<int32_t>(q), y = 400 + 36 * static_cast<int32_t>(k);
            uint32_t lamp = kNoAnswer;
            if (measured_[q])
            {
                const uint64_t m = (*measured_[q])[k], e = expected_[k];
                lamp = (k == 2u ? m >= e : m == e) ? kRight : kWrong;
            }
            paint.clearValue = Common::Colour::FromHex(lamp).AsClearValue();
            VkClearRect rect = Rect(x + 8, y, 20u, 24u);
            vkCmdClearAttachments(cb, 1u, &paint, 1u, &rect);
            paint.clearValue = Common::Colour::FromHex(kExpectedBar).AsClearValue();
            rect = Rect(x + 36, y, 150u, 24u);
            vkCmdClearAttachments(cb, 1u, &paint, 1u, &rect);
            if (!measured_[q] || (*measured_[q])[k] == 0u)
                continue;
            const double share = double((*measured_[q])[k]) / double(expected_[k]);
            const uint32_t length = static_cast<uint32_t>(std::min(std::lround(150.0 * share), 154l));
            paint.clearValue = Common::Colour::FromHex(kMeasuredBar).AsClearValue();
            rect = Rect(x + 36, y + 8, length, 8u);
            vkCmdClearAttachments(cb, 1u, &paint, 1u, &rect);
        }
}
//@@ step 12

Result<void> Telescope::ExecuteIteration(Frame& frame)
{
//@@ step 15
    if (frame.Index() > 0u)
        if (auto read = ReadStatistics(); !read)
            return read;

//@@ step 12
    const VkCommandBuffer cb = frame.CommandBuffer();
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cb, &begin);
//@@ step 15
    queries_->Reset(cb);
//@@ step 13

    // The generator, twice: the sky's draws, and the planted pass's, one table entry wrong.
    generator_->Bind(cb);
    for (uint32_t d = 0; d < 2u; ++d)
    {
        View view = kView;
        view.plant = d;
        vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, generator_->Layout(), 0, 1, &drawSets_[d], 0,
                                nullptr);
        vkCmdPushConstants(cb, generator_->Layout(), VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof(view), &view);
        vkCmdDispatch(cb, 1u, 1u, 1u);
    }
//@@ step 14
    // What it wrote is read as commands by the draws, and by their vertex shader.
    Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                              VK_PIPELINE_STAGE_2_DRAW_INDIRECT_BIT | VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT,
                              VK_ACCESS_2_INDIRECT_COMMAND_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_READ_BIT);
//@@ step 12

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
//@@ step 16
    RecordPanel(cb);
//@@ step 14

    // The sky, in its own viewport, the 384 rows above the panel.
    const VkViewport viewport{0.f, 0.f, 512.f, 384.f, 0.f, 1.f};
    const VkRect2D   scissor{{0, 0}, {512u, 384u}};
    vkCmdSetViewport(cb, 0u, 1u, &viewport);
    vkCmdSetScissor(cb, 0u, 1u, &scissor);
    sky_->Bind(cb);
    vkCmdPushConstants(cb, sky_->Layout(), VK_SHADER_STAGE_FRAGMENT_BIT, 0u, sizeof(kView), &kView);
    vkCmdDraw(cb, 3u, 1u, 0u, 0u);

//@@ step 14 until 15
    // The stars: every command in one call; then the planted pass's, small.
//@@ step 15
    // The stars: every command in one call, inside query 0; then the planted pass's, small, inside query 1.
//@@ step 14
    starsPipeline_->Bind(cb);
    pool_->BindAsVertexBuffer(cb);
    const VkViewport inset{384.f, 400.f, 128.f, 96.f, 0.f, 1.f};
    const VkRect2D   insetScissor{{384, 400}, {128u, 96u}};
    for (uint32_t d = 0; d < 2u; ++d)
    {
        if (d == 1u)
        {
            vkCmdSetViewport(cb, 0u, 1u, &inset);
            vkCmdSetScissor(cb, 0u, 1u, &insetScissor);
        }
        vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, starsPipeline_->Layout(), 0, 1, &drawSets_[d], 0,
                                nullptr);
//@@ step 15
        queries_->Begin(cb, d);
//@@ step 14
        vkCmdDrawIndirect(cb, draws_[d]->Handle(), offsetof(Draws, commands), kMeshes, sizeof(VkDrawIndirectCommand));
//@@ step 15
        queries_->End(cb, d);
//@@ step 14
    }
//@@ step 12
    vkCmdEndRendering(cb);
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                               frame.Target().FinalLayout());
    vkEndCommandBuffer(cb);
    return frame.Submit(cb);
}

} // namespace Apps
//@@ end
