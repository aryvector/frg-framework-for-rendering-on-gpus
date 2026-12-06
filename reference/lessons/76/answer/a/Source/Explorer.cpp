//@@ step 8
#include "Explorer.hpp"

//@@ step 9
#include <Core/Log.hpp>
//@@ step 8
#include <Framework/Steps.hpp>
//@@ step 10
#include <Pipelines/GraphicsPipelineBuilder.hpp>
//@@ step 8

using namespace FRG;
using namespace FRG::Core;
using namespace FRG::Framework;

namespace Apps
{
//@@ step 9

namespace
{
constexpr uint32_t kMapSide        = 2048u;   // texels across and down: 16 x 16 tiles of 128
//@@ step 10
constexpr float    kWantedRadius   = 176.f;   // texels: the camera wants every tile this circle touches
//@@ step 11
constexpr uint32_t kFramesInFlight = 1u;      // the framework waits for each frame's fence before the next
//@@ step 10

// The camera's path: a survey, swinging east and west across the map as it drifts south. In texels.
glm::vec2 CameraAt(uint64_t frame)
{
    const float f = static_cast<float>(frame);
    return {1024.f + 760.f * std::sin(0.12f * f), 250.f + 10.f * f};
}
//@@ step 12

// ---- The world (given in the README): a height at every texel from value noise, then coloured and shaded. ----

// A number from 0 to 1 for a lattice point: an integer hash (it must be the same for the same point, every time).
float Lattice(int32_t x, int32_t y, uint32_t seed)
{
    uint32_t h = static_cast<uint32_t>(x) * 0x8DA6B343u ^ static_cast<uint32_t>(y) * 0xD8163841u ^ seed * 0xCB1AB31Fu;
    h ^= h >> 13u;
    h *= 0x5BD1E995u;
    h ^= h >> 15u;
    return static_cast<float>(h & 0xFFFFFFu) / 16777216.f;
}

float Smooth(float t) { return t * t * (3.f - 2.f * t); }

// Value noise of one octave: the four lattice points around (x, y), cells of side `cell` texels, blended smoothly.
float ValueNoise(float x, float y, float cell, uint32_t seed)
{
    const float   fx = x / cell, fy = y / cell;
    const float   ix = std::floor(fx), iy = std::floor(fy);
    const int32_t x0 = static_cast<int32_t>(ix), y0 = static_cast<int32_t>(iy);
    const float   tx = Smooth(fx - ix), ty = Smooth(fy - iy);
    const float   a = Lattice(x0, y0, seed), b = Lattice(x0 + 1, y0, seed);
    const float   c = Lattice(x0, y0 + 1, seed), d = Lattice(x0 + 1, y0 + 1, seed);
    return (a + (b - a) * tx) + ((c + (d - c) * tx) - (a + (b - a) * tx)) * ty;
}

// The height of the world at texel (x, y), from 0 to 1: six octaves, from cells of 512 texels down to 16.
float Height(float x, float y, uint32_t seed)
{
    float height = 0.f, amplitude = 0.5f, cell = 512.f, total = 0.f;
    for (uint32_t octave = 0u; octave < 6u; ++octave)
    {
        height += amplitude * ValueNoise(x, y, cell, seed + octave);
        total += amplitude;
        amplitude *= 0.5f;
        cell *= 0.5f;
    }
    return height / total;
}

glm::vec3 Mix(glm::vec3 a, glm::vec3 b, float t) { return a + (b - a) * std::clamp(t, 0.f, 1.f); }

// The colour of the world at height h with the light `shade` (1 is full light): water, sand, grass, forest, rock, snow.
glm::vec3 Paint(float h, float shade)
{
    constexpr float kSea = 0.47f;
    if (h < kSea)
        return Mix({0.06f, 0.16f, 0.38f}, {0.16f, 0.45f, 0.66f}, (h - 0.30f) / (kSea - 0.30f));
    glm::vec3 land;
    if (h < 0.49f)      land = {0.86f, 0.79f, 0.55f};                                        // sand
    else if (h < 0.60f) land = Mix({0.42f, 0.62f, 0.27f}, {0.18f, 0.42f, 0.20f}, (h - 0.49f) / 0.11f);   // grass to forest
    else if (h < 0.70f) land = Mix({0.18f, 0.42f, 0.20f}, {0.48f, 0.43f, 0.38f}, (h - 0.60f) / 0.10f);   // to rock
    else                land = Mix({0.48f, 0.43f, 0.38f}, {0.96f, 0.96f, 0.98f}, (h - 0.70f) / 0.05f);   // to snow
    return land * shade;
}

uint32_t PackRgba8(glm::vec3 c)
{
    const auto byte = [](float v) { return static_cast<uint32_t>(std::lround(std::clamp(v, 0.f, 1.f) * 255.f)); };
    return byte(c.r) | byte(c.g) << 8u | byte(c.b) << 16u | 255u << 24u;   // R8G8B8A8_UNORM: red in the first byte
}

// One tile's texels, row by row: the height of each texel and of its neighbours, a light from the north-west.
void PaintTile(uint32_t tileX, uint32_t tileY, uint32_t side, uint32_t seed, std::span<uint32_t> out)
{
    const glm::vec3 light = glm::normalize(glm::vec3{-1.f, -1.f, 1.2f});
    for (uint32_t y = 0u; y < side; ++y)
        for (uint32_t x = 0u; x < side; ++x)
        {
            const float px = static_cast<float>(tileX * side + x) + 0.5f;
            const float py = static_cast<float>(tileY * side + y) + 0.5f;
            const float h  = Height(px, py, seed);
            const float dx = Height(px + 1.f, py, seed) - Height(px - 1.f, py, seed);
            const float dy = Height(px, py + 1.f, seed) - Height(px, py - 1.f, seed);
            const glm::vec3 normal = glm::normalize(glm::vec3{-dx * 60.f, -dy * 60.f, 1.f});
            const float shade = std::clamp(0.45f + 0.75f * glm::dot(normal, light), 0.f, 1.2f);
            out[y * side + x] = PackRgba8(Paint(h, shade));
        }
}
//@@ step 9
} // namespace
//@@ step 8

Explorer::Explorer() : App("Explorer", "A map far larger than its memory, streamed a tile at a time")
{
//@@ step 11
    AddOption("budget", "Pages of memory for the map: the most tiles resident at once", budget_);
    AddOption("uploads", "The most tiles loaded in one frame", uploads_);
//@@ step 12
    AddOption("seed", "Which world", seed_);
//@@ step 8
}

Result<void> Explorer::Setup()
{
    return RunSteps("Setup", {
        {"device", [&] {
             Devices::DeviceFeatureSet features;
             features.GraphicsOperations()
                 .Require(&VkPhysicalDeviceFeatures::sparseBinding)
                 .Require(&VkPhysicalDeviceFeatures::sparseResidencyImage2D)
                 .Require(&VkPhysicalDeviceFeatures::shaderResourceResidency);
             return CreateDevice(std::move(features));
         }},
//@@ step 9
        {"map", [&] { return MakeMap(); }},
//@@ step 11
        {"pages", [&] { return MakePages(); }},
//@@ step 10
        {"set", [&] { return MakeSet(); }},
        {"pipeline", [&] { return MakePipeline(); }},
//@@ step 8
    });
}
//@@ step 9

Result<void> Explorer::MakeMap()
{
    mapDesc_.extent    = {kMapSide, kMapSide};
    mapDesc_.format    = VK_FORMAT_R8G8B8A8_UNORM;
    mapDesc_.usage     = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
    mapDesc_.flags     = VK_IMAGE_CREATE_SPARSE_BINDING_BIT | VK_IMAGE_CREATE_SPARSE_RESIDENCY_BIT;
    mapDesc_.debugName = "map";
    const VkImageCreateInfo info = Resources::MakeImageCreateInfo(mapDesc_);
    if (vkCreateImage(Device().Handle(), &info, nullptr, &map_) != VK_SUCCESS)
        return Failed(ErrorCode::VulkanCallFailed, "vkCreateImage of the sparse map failed");
    if (auto asked = GpuMemory::QuerySparseLayout(Device(), map_, mapDesc_.extent, 1u).MoveInto(layout_); !asked)
        return asked;
    tilesAcross_ = GpuMemory::TilesInLevel(layout_, 0u).width;
    LogInfo() << LogCategory() << "the map: " << kMapSide << " x " << kMapSide << ", tiles of " << layout_.tile.width
              << " x " << layout_.tile.height << ", " << tilesAcross_ << " x " << GpuMemory::TilesInLevel(layout_, 0u).height
              << " tiles, " << layout_.pageBytes / 1024u << " KiB a page" << End();
    Resources::ImageViewDesc view;
    view.debugName = "map";
    return Resources::ImageView::Create(Device(), map_, mapDesc_, view).MoveInto(mapView_);
}

//@@ step 11
Result<void> Explorer::MakePages()
{
    if (budget_ < 1u || uploads_ < 1u)
        return Failed(ErrorCode::InvalidArgument, "--budget and --uploads must be at least 1");
    VkMemoryAllocateInfo info{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
    info.allocationSize  = layout_.pageBytes * budget_;
    info.memoryTypeIndex = static_cast<uint32_t>(std::countr_zero(layout_.memoryTypeBits));
    if (vkAllocateMemory(Device().Handle(), &info, nullptr, &pages_) != VK_SUCCESS)
        return Failed(ErrorCode::VulkanCallFailed, "vkAllocateMemory of the pages failed");
    for (uint32_t page = budget_; page > 0u; --page)
        freePages_.push_back((page - 1u) * layout_.pageBytes);   // page 0 at the back: taken first
    pageOf_.assign(static_cast<size_t>(tilesAcross_) * tilesAcross_, 0u);
    LogInfo() << LogCategory() << "the budget: " << budget_ << " pages, " << info.allocationSize / 1024u << " KiB" << End();
    return Ok();
}

//@@ step 10
Result<void> Explorer::MakeSet()
{
    if (auto made = Resources::SamplerBuilder()
                        .SetFilter(Resources::Filter::Linear)
                        .SetAddressMode(Resources::AddressMode::ClampToEdge)
                        .SetDebugName("map sampler")
                        .Build(Device())
                        .MoveInto(sampler_);
        !made)
        return made;
    if (auto made = Descriptors::DescriptorSetLayoutBuilder()
                        .AddBinding(0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_SHADER_STAGE_FRAGMENT_BIT)
                        .Build(Device())
                        .MoveInto(setLayout_);
        !made)
        return made;
    if (auto made = Descriptors::DescriptorAllocatorBuilder()
                        .SetSetsPerPool(1)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1)
                        .Build(Device())
                        .MoveInto(sets_);
        !made)
        return made;
    if (auto made = sets_->Allocate(*setLayout_).MoveInto(set_); !made)
        return made;
    Descriptors::DescriptorWriter()
        .WriteImage(0, mapView_->Handle(), sampler_->Handle(), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                    VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER)
        .Update(Device(), set_);
    return Ok();
}

Result<void> Explorer::MakePipeline()
{
    return Pipelines::GraphicsPipelineBuilder()
        .AddShader(ShaderPath("Shaders/map.vert"))
        .AddShader(ShaderPath("Shaders/map.frag"))
        .AddColorAttachment(TargetFormat())
        .AddDescriptorSetLayout(*setLayout_)
        .AddPushConstantRange(VK_SHADER_STAGE_FRAGMENT_BIT, 0u, sizeof(View))
        .Build(Device())
        .MoveInto(pipeline_);
}

//@@ step 11
// Every tile the camera's circle touches, the nearest first (by the distance to its middle, then by its id).
std::vector<uint32_t> Explorer::WantedTiles(glm::vec2 camera) const
{
    const float side = static_cast<float>(layout_.tile.width);
    std::vector<std::pair<float, uint32_t>> near;
    for (uint32_t ty = 0u; ty < tilesAcross_; ++ty)
        for (uint32_t tx = 0u; tx < tilesAcross_; ++tx)
        {
            const glm::vec2 corner{static_cast<float>(tx) * side, static_cast<float>(ty) * side};
            const glm::vec2 nearest = glm::clamp(camera, corner, corner + side);   // the tile's point nearest the camera
            if (glm::length(camera - nearest) <= kWantedRadius)
                near.push_back({glm::length(camera - (corner + 0.5f * side)), ty * tilesAcross_ + tx});
        }
    std::sort(near.begin(), near.end());
    std::vector<uint32_t> ids;
    for (const auto& n : near)
        ids.push_back(n.second);
    return ids;
}

bool Explorer::IsResident(uint32_t id) const
{
    return std::any_of(resident_.begin(), resident_.end(), [id](const auto& r) { return r.id == id; });
}

// The streamer: which wanted tiles to load this frame, what to evict for them, and the binds. Returns the tiles loaded.
Result<std::vector<uint32_t>> Explorer::Stream(uint64_t frame, glm::vec2 camera)
{
    const std::vector<uint32_t> wanted = WantedTiles(camera);

    // A wanted tile that is resident is used by this frame.
    for (auto& r : resident_)
        if (std::find(wanted.begin(), wanted.end(), r.id) != wanted.end())
            r.lastUsedFrame = frame;

    // The missing ones, nearest first, up to the uploads of one frame; room made by the least recently used.
    const auto tileOf = [&](uint32_t id) { return GpuMemory::TileCoord{id % tilesAcross_, id / tilesAcross_, 0u}; };
    std::vector<GpuMemory::TileBinding>  plan;
    std::vector<VkSparseImageMemoryBind> binds;
    std::vector<uint32_t>                loaded;
    uint32_t                             evicted = 0u;
    for (const uint32_t id : wanted)
    {
        if (IsResident(id))
            continue;
        if (loaded.size() == uploads_)
            break;
        const GpuMemory::EvictionPlan room =
            GpuMemory::ChooseEvictions(resident_, layout_.pageBytes * budget_, layout_.pageBytes, frame, kFramesInFlight);
        if (!room.fits)
            break;
        for (const uint32_t victim : room.evict)
        {
            std::erase_if(resident_, [victim](const auto& r) { return r.id == victim; });
            freePages_.push_back(pageOf_[victim]);
            plan.push_back({tileOf(victim), std::nullopt});
            binds.push_back(GpuMemory::MakeTileBind(layout_, tileOf(victim), VK_NULL_HANDLE, 0u));
            ++evicted;
        }
        const VkDeviceSize page = freePages_.back();
        freePages_.pop_back();
        resident_.push_back({id, layout_.pageBytes, 0.f, frame});
        pageOf_[id] = page;
        plan.push_back({tileOf(id), page});
        binds.push_back(GpuMemory::MakeTileBind(layout_, tileOf(id), pages_, page));
        loaded.push_back(id);
    }

    // The binds, checked first (the layer reports few of a bind's mistakes), then made.
    const std::vector<std::string> problems =
        GpuMemory::ValidateTileBindings(layout_, plan, layout_.pageBytes * budget_, false);
    if (!problems.empty())
        return Failed(ErrorCode::InvalidArgument, problems.front()).GetError();
    if (auto bound = GpuMemory::BindSparse(Device(), map_, binds, {}); !bound)
        return bound.GetError();
    const auto waiting = std::count_if(wanted.begin(), wanted.end(), [&](uint32_t id) { return !IsResident(id); });
    LogInfo() << LogCategory() << "frame " << frame << ": " << wanted.size() << " tiles wanted, " << loaded.size()
              << " loaded, " << evicted << " evicted, " << waiting << " waiting, " << resident_.size() << " resident"
              << End();
    return loaded;
}

//@@ step 12
// The loaded tiles' texels, painted on the CPU, one tile after another in a staging buffer; one copy region a tile.
Result<void> Explorer::Upload(std::span<const uint32_t> loaded, VkCommandBuffer cb)
{
    if (loaded.empty())
        return Ok();
    const uint32_t side          = layout_.tile.width;
    const size_t   texelsPerTile = static_cast<size_t>(side) * side;
    std::vector<uint32_t>          texels(texelsPerTile * loaded.size());
    std::vector<VkBufferImageCopy> copies;
    for (size_t i = 0; i < loaded.size(); ++i)
    {
        const uint32_t tx = loaded[i] % tilesAcross_, ty = loaded[i] / tilesAcross_;
        PaintTile(tx, ty, side, seed_, std::span(texels).subspan(i * texelsPerTile, texelsPerTile));
        VkBufferImageCopy copy{};
        copy.bufferOffset     = i * texelsPerTile * sizeof(uint32_t);
        copy.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
        copy.imageOffset      = {static_cast<int32_t>(tx * side), static_cast<int32_t>(ty * side), 0};
        copy.imageExtent      = {side, side, 1u};
        copies.push_back(copy);
    }
    // The staging buffer is a member: the copy reads it when the frame runs, after this function has returned.
    if (auto made = Resources::HostBuffer(Device(), Allocator(), std::span<const uint32_t>(texels),
                                          VK_BUFFER_USAGE_TRANSFER_SRC_BIT, "staging")
                        .MoveInto(staging_);
        !made)
        return made;
    Resources::TransitionImage(cb, map_, VK_IMAGE_ASPECT_COLOR_BIT, mapLayout_, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    vkCmdCopyBufferToImage(cb, staging_->Handle(), map_, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                           static_cast<uint32_t>(copies.size()), copies.data());
    Resources::TransitionImage(cb, map_, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                               VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
    mapLayout_ = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    return Ok();
}

//@@ step 8
Result<void> Explorer::ExecuteIteration(Frame& frame)
{
    const VkCommandBuffer cb = frame.CommandBuffer();
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cb, &begin);
//@@ step 8 until 10

    // The target, cleared to the chart's colour, then left as the framework expects.
    const VkImage target = frame.Target().Image();
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    const VkClearColorValue chart{{0.090f, 0.110f, 0.165f, 1.f}};
    const VkImageSubresourceRange all{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
    vkCmdClearColorImage(cb, target, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &chart, 1u, &all);
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                               frame.Target().FinalLayout());
//@@ step 10

    const glm::vec2 camera = CameraAt(frame.Index());
//@@ step 11
    std::vector<uint32_t> loaded;
    if (auto streamed = Stream(frame.Index(), camera).MoveInto(loaded); !streamed)
        return streamed;
//@@ step 12
    if (auto uploaded = Upload(loaded, cb); !uploaded)
        return uploaded;
//@@ step 10
    // The shader reads the map in SHADER_READ_ONLY_OPTIMAL: until an upload has moved it there, move it now.
    if (mapLayout_ == VK_IMAGE_LAYOUT_UNDEFINED)
    {
        Resources::TransitionImage(cb, map_, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                                   VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
        mapLayout_ = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    }

    // The map over the whole target: one triangle, the fragment shader.
    const VkImage target = frame.Target().Image();
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
    VkRenderingAttachmentInfo colour{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
    colour.imageView   = frame.Target().View();
    colour.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    colour.loadOp      = VK_ATTACHMENT_LOAD_OP_DONT_CARE;   // the triangle covers every pixel
    colour.storeOp     = VK_ATTACHMENT_STORE_OP_STORE;
    VkRenderingInfo rendering{VK_STRUCTURE_TYPE_RENDERING_INFO};
    rendering.renderArea           = frame.Target().Area();
    rendering.layerCount           = 1u;
    rendering.colorAttachmentCount = 1u;
    rendering.pColorAttachments    = &colour;
    vkCmdBeginRendering(cb, &rendering);
    pipeline_->Bind(cb);
    frame.SetViewportAndScissor(cb);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline_->Layout(), 0, 1, &set_, 0, nullptr);
    const View view{camera / static_cast<float>(kMapSide), kWantedRadius / static_cast<float>(kMapSide),
                    static_cast<float>(tilesAcross_), static_cast<float>(frame.Index())};
    vkCmdPushConstants(cb, pipeline_->Layout(), VK_SHADER_STAGE_FRAGMENT_BIT, 0u, sizeof(View), &view);
    vkCmdDraw(cb, 3u, 1u, 0u, 0u);
    vkCmdEndRendering(cb);
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                               frame.Target().FinalLayout());
//@@ step 8

    vkEndCommandBuffer(cb);
    return frame.Submit(cb);
}
//@@ step 9

// The map and its pages are the app's own Vulkan objects: the framework calls this with the device idle.
Result<void> Explorer::Cleanup()
{
    mapView_.reset();
    if (map_ != VK_NULL_HANDLE)
        vkDestroyImage(Device().Handle(), map_, nullptr);
    map_ = VK_NULL_HANDLE;
//@@ step 11
    if (pages_ != VK_NULL_HANDLE)
        vkFreeMemory(Device().Handle(), pages_, nullptr);
    pages_ = VK_NULL_HANDLE;
//@@ step 9
    return Ok();
}
//@@ step 8

} // namespace Apps
//@@ end
