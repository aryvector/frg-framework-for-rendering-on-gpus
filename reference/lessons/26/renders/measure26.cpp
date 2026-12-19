// Lesson 26's measurements on the course's GPU, built against the reference engine (make.py): what images ask of memory,
// what the validation layer says of barriers, standard and with synchronization validation on, layers drawn with
// gl_Layer, and samplers with anisotropy. The canvas is the tests' own (GpuCanvas.hpp).
#include "TestSupport.hpp"
#include "GpuCanvas.hpp"
#include <Pipelines/GraphicsPipelineBuilder.hpp>
#include <Resources/Image.hpp>
#include <Resources/Sampler.hpp>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <string>
#include <vector>
using namespace FRG::Core;
using namespace FRG::Devices;
using namespace FRG::GpuMemory;
using namespace FRG::Resources;
using namespace FRG::Commands;
using namespace FRG::Pipelines;

namespace {
const std::string kDir = FRGP_REPO "/reference/generators/test26/";
std::shared_ptr<MemorySink> gSink;

// Layer 1.4.357 no longer starts every message with its ID (and a hazard's text need not name it), so the ID is taken from
// the callback's pMessageIdName by a messenger of the program's own, one per canvas. Every message is also written whole
// to make.messages.txt, next to make.out, so the page's words about it can be checked.
struct Message { std::string id, text; };
std::vector<Message> gMessages;
FILE* gFull = nullptr;
void ClearMessages() { gMessages.clear(); gSink->Clear(); }
// The tests' own messenger stops every call the layer reports as an error (GpuDevice.hpp, StopReportedCalls): the layer
// skips the call. Here the point is what the commands do as written, and what the layer says of them, so it is switched
// off on every canvas this program makes; the layer still reports each error, to this messenger.
class IdMessages final
{
public:
    explicit IdMessages(FRG::Test::Canvas& c, bool stopOff = true) : instance_{c.gpu.instance.Handle()}
    {
        if (stopOff) c.gpu.stop = FRG::Test::StopReportedCalls();   // stopOff false: the tests' messenger stays, as under the tests
        const auto create = reinterpret_cast<PFN_vkCreateDebugUtilsMessengerEXT>(vkGetInstanceProcAddr(instance_, "vkCreateDebugUtilsMessengerEXT"));
        destroy_ = reinterpret_cast<PFN_vkDestroyDebugUtilsMessengerEXT>(vkGetInstanceProcAddr(instance_, "vkDestroyDebugUtilsMessengerEXT"));
        REQUIRE(create); REQUIRE(destroy_);
        VkDebugUtilsMessengerCreateInfoEXT mi{VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT};
        mi.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
        mi.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT;
        mi.pfnUserCallback = [](VkDebugUtilsMessageSeverityFlagBitsEXT, VkDebugUtilsMessageTypeFlagsEXT,
                                const VkDebugUtilsMessengerCallbackDataEXT* d, void*) -> VkBool32 {
            gMessages.push_back({d->pMessageIdName ? d->pMessageIdName : "(no ID)", d->pMessage ? d->pMessage : ""});
            return VK_FALSE;   // the call goes on
        };
        REQUIRE(create(instance_, &mi, nullptr, &messenger_) == VK_SUCCESS);
    }
    ~IdMessages() { if (messenger_ != VK_NULL_HANDLE) destroy_(instance_, messenger_, nullptr); }
    IdMessages(const IdMessages&) = delete;
    IdMessages& operator=(const IdMessages&) = delete;
private:
    VkInstance instance_{VK_NULL_HANDLE};
    PFN_vkDestroyDebugUtilsMessengerEXT destroy_{nullptr};
    VkDebugUtilsMessengerEXT messenger_{VK_NULL_HANDLE};
};
void Whole(const char* title)
{
    if (!gFull) return;
    std::fprintf(gFull, "== %s\n", title);
    for (const auto& m : gMessages) {
        std::string t = m.text;
        for (char& ch : t) if (ch == '\n') ch = ' ';
        std::fprintf(gFull, "  [%s] %s\n", m.id.c_str(), t.c_str());
    }
}
// The validation errors since the last call, one line each: the layer's message ID.
void Report(const char* title)
{
    Whole(title);
    std::printf("== %s\n", title);
    for (const auto& m : gMessages) std::printf("  validation: %s\n", m.id.c_str());
    if (gMessages.empty()) std::printf("  validation: nothing\n");
    ClearMessages();
}
// The same, with the Vulkan call the message names first ("vkCmdPipelineBarrier2(): ...") and, for a hazard, what came
// before (prior_usage, command), where the text has them.
void ReportDetail(const char* title)
{
    Whole(title);
    std::printf("== %s\n", title);
    for (const auto& msg : gMessages) {
        const std::string& m = msg.text;
        std::string line = msg.id;
        const auto call = m.find("vk");
        if (call != std::string::npos && m.find("()", call) != std::string::npos && m.find("()", call) < call + 48)
            line += ", in " + m.substr(call, m.find("()", call) + 2 - call);
        for (const char* key : {"prior_usage: ", "command: "}) {
            const auto k = m.find(key);
            if (k != std::string::npos) line += ", " + m.substr(k, m.find_first_of(",)\n", k) - k);
        }
        std::printf("  validation: %s\n", line.c_str());
    }
    if (gMessages.empty()) std::printf("  validation: nothing\n");
    ClearMessages();
}
// One sync2 image barrier with the masks given, over every level and layer, or one level.
void Barrier(VkCommandBuffer cb, VkImage image, VkImageAspectFlags aspect, VkImageLayout from, VkImageLayout to, VkPipelineStageFlags2 ss,
             VkAccessFlags2 sa, VkPipelineStageFlags2 ds, VkAccessFlags2 da, uint32_t levels = VK_REMAINING_MIP_LEVELS)
{
    VkImageMemoryBarrier2 b{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2};
    b.srcStageMask = ss; b.srcAccessMask = sa; b.dstStageMask = ds; b.dstAccessMask = da; b.oldLayout = from; b.newLayout = to;
    b.srcQueueFamilyIndex = b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED; b.image = image; b.subresourceRange = {aspect, 0u, levels, 0u, VK_REMAINING_ARRAY_LAYERS};
    VkDependencyInfo d{VK_STRUCTURE_TYPE_DEPENDENCY_INFO}; d.imageMemoryBarrierCount = 1u; d.pImageMemoryBarriers = &b;
    vkCmdPipelineBarrier2(cb, &d);
}
Image MakeImage(FRG::Test::Canvas& c, ImageBuilder b)
{
    auto i = b.Build(c.gpu.device, *c.allocator);
    REQUIRE_MESSAGE(i, (i ? "" : i.GetError().Detail()));
    return std::move(i).Value();
}
Buffer MakeBuffer(FRG::Test::Canvas& c, VkDeviceSize size, VkBufferUsageFlags usage, MemoryUsage memory)
{
    auto b = BufferBuilder().SetSize(size).AddUsage(usage).SetMemory(memory).Build(c.gpu.device, *c.allocator);
    REQUIRE(b);
    return std::move(b).Value();
}
VkBufferImageCopy Region(uint32_t side, uint32_t layer = 0u)
{
    VkBufferImageCopy r{};
    r.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, layer, 1u};
    r.imageExtent = {side, side, 1u};
    return r;
}
} // namespace

TEST_CASE("Lesson 26 measurements")
{
    FRG_REQUIRE_GPU();
    gSink = std::make_shared<MemorySink>();
    Log::AddSink(gSink);
    gFull = std::fopen(FRGP_REPO "/reference/lessons/26/renders/make.messages.txt", "w");
    VkPhysicalDeviceFeatures2 aniso{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};
    aniso.features.samplerAnisotropy = VK_TRUE;
    {
        auto c = FRG::Test::MakeCanvas();
        IdMessages ids(*c);
        const VkPhysicalDeviceLimits& l = c->gpu.device.Properties().limits;
        VkPhysicalDeviceFeatures have{};
        vkGetPhysicalDeviceFeatures(c->gpu.device.PhysicalHandle(), &have);
        std::printf("== the course's GPU: %s\n", c->gpu.device.Properties().deviceName);
        std::printf("  bufferImageGranularity %llu, maxImageArrayLayers %u, maxSamplerAnisotropy %g, samplerAnisotropy %s\n",
                    (unsigned long long)l.bufferImageGranularity, l.maxImageArrayLayers, double(l.maxSamplerAnisotropy), have.samplerAnisotropy ? "offered" : "not offered");
        // ------------------------------------------------------------------------------- what images ask of memory
        std::printf("== what an image asks of memory, and ImageMemoryShape for a granularity of 64 and of 1024\n");
        struct Case { const char* what; uint32_t side; VkFormat format; uint32_t mips; VkImageTiling tiling; };
        for (const Case& k : {Case{"1 x 1 R8_UNORM", 1u, VK_FORMAT_R8_UNORM, 1u, VK_IMAGE_TILING_OPTIMAL},
                              Case{"16 x 16 R8G8B8A8_UNORM", 16u, VK_FORMAT_R8G8B8A8_UNORM, 1u, VK_IMAGE_TILING_OPTIMAL},
                              Case{"16 x 16 R8G8B8A8_UNORM, 5 mip levels", 16u, VK_FORMAT_R8G8B8A8_UNORM, 5u, VK_IMAGE_TILING_OPTIMAL},
                              Case{"100 x 100 R8G8B8A8_UNORM", 100u, VK_FORMAT_R8G8B8A8_UNORM, 1u, VK_IMAGE_TILING_OPTIMAL},
                              Case{"16 x 16 D32_SFLOAT", 16u, VK_FORMAT_D32_SFLOAT, 1u, VK_IMAGE_TILING_OPTIMAL},
                              Case{"16 x 16 R8G8B8A8_UNORM, LINEAR", 16u, VK_FORMAT_R8G8B8A8_UNORM, 1u, VK_IMAGE_TILING_LINEAR}}) {
            ImageBuilder b;
            b.SetExtent(k.side, k.side).SetFormat(k.format).SetMipLevels(k.mips).SetTiling(k.tiling).AddUsage(VK_IMAGE_USAGE_TRANSFER_DST_BIT);
            const VkImageCreateInfo ci = MakeImageCreateInfo(b.Desc());
            VkImage h = VK_NULL_HANDLE;
            REQUIRE(vkCreateImage(c->gpu.device.Handle(), &ci, nullptr, &h) == VK_SUCCESS);
            VkMemoryRequirements req{};
            vkGetImageMemoryRequirements(c->gpu.device.Handle(), h, &req);
            vkDestroyImage(c->gpu.device.Handle(), h, nullptr);
            const MemoryShape s64 = ImageMemoryShape(req, 64u, k.tiling), s1k = ImageMemoryShape(req, 1024u, k.tiling);
            std::printf("  %-38s size %6llu align %3llu  ->  64: %6llu, %4llu   1024: %6llu, %4llu\n", k.what, (unsigned long long)req.size,
                        (unsigned long long)req.alignment, (unsigned long long)s64.size, (unsigned long long)s64.alignment,
                        (unsigned long long)s1k.size, (unsigned long long)s1k.alignment);
        }
        // ------------------------------------------------------------------------------- a view where none is allowed
        {
            ImageBuilder b;
            b.SetExtent(16u, 16u).AddUsage(VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT);
            const VkImageCreateInfo ci = MakeImageCreateInfo(b.Desc());
            VkImage h = VK_NULL_HANDLE;
            REQUIRE(vkCreateImage(c->gpu.device.Handle(), &ci, nullptr, &h) == VK_SUCCESS);
            VkMemoryRequirements req{};
            vkGetImageMemoryRequirements(c->gpu.device.Handle(), h, &req);
            auto a = c->allocator->Allocate(req.size, req.alignment, req.memoryTypeBits, MemoryUsage::DeviceLocal);
            REQUIRE(a);
            REQUIRE(vkBindImageMemory(c->gpu.device.Handle(), h, a->memory, a->offset) == VK_SUCCESS);
            ClearMessages();
            const VkImageViewCreateInfo vi = MakeImageViewCreateInfo(b.Desc(), h);
            VkImageView v = VK_NULL_HANDLE;
            const VkResult r = vkCreateImageView(c->gpu.device.Handle(), &vi, nullptr, &v);
            char t[160];
            std::snprintf(t, sizeof t, "a view of an image whose usage is only TRANSFER_SRC and TRANSFER_DST: vkCreateImageView returned %d, %s", int(r), v ? "a view" : "no view");
            Report(t);
            vkDestroyImageView(c->gpu.device.Handle(), v, nullptr);
            vkDestroyImage(c->gpu.device.Handle(), h, nullptr);
            c->allocator->Free(*a);
            const Image engine = MakeImage(*c, std::move(b));
            std::printf("== the framework's Image::Create for that usage: View() is %s\n", engine.View() ? "a view" : "null");
        }
    }
    // ----------------------------------------------------------------------------------- the copy and its barrier
    std::vector<uint32_t> pixels(256);
    for (uint32_t i = 0; i < 256u; ++i) pixels[i] = 0xFF000000u | (i * 0x010101u);
    for (const bool sync : {false, true}) {
        FRG::Test::CanvasOptions o;
        o.synchronizationValidation = sync;
        auto c = FRG::Test::MakeCanvas(o);
        IdMessages ids(*c);
        const Image image = MakeImage(*c, std::move(ImageBuilder().SetExtent(16u, 16u).AddUsage(VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT)));
        Buffer up = MakeBuffer(*c, 1024u, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, MemoryUsage::HostVisible);
        REQUIRE(up.Write(std::as_bytes(std::span(pixels))));
        const Buffer down = MakeBuffer(*c, 1024u, VK_BUFFER_USAGE_TRANSFER_DST_BIT, MemoryUsage::HostCached);
        for (const int how : {0, 1, 2}) {
            ClearMessages();
            auto ran = ImmediateSubmit(c->gpu.device, *c->pool, [&](VkCommandBuffer cb) {
                TransitionImage(cb, image.Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
                const VkBufferImageCopy r = Region(16u);
                vkCmdCopyBufferToImage(cb, up.Handle(), image.Handle(), VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1u, &r);
                if (how == 0) TransitionImage(cb, image.Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
                else if (how == 1) Barrier(cb, image.Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                                           VK_PIPELINE_STAGE_2_NONE, VK_ACCESS_2_NONE, VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_READ_BIT);
                else Barrier(cb, image.Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                             VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_NONE, VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_READ_BIT);
                vkCmdCopyImageToBuffer(cb, image.Handle(), VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, down.Handle(), 1u, &r);
                RecordHostReadBarrier(cb, VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
            });
            REQUIRE(ran);
            const auto* got = static_cast<const uint32_t*>(down.MappedData());
            int same = 0;
            for (uint32_t i = 0; i < 256u; ++i) same += got[i] == pixels[i];
            const char* what = how == 0 ? "TransitionImage (source TRANSFER, TRANSFER_WRITE)"
                             : how == 1 ? "a barrier with no source at all (NONE, NONE)"
                                        : "a barrier with the stage but not the write (TRANSFER, NONE)";
            char t[240];
            std::snprintf(t, sizeof t, "%s: copy in, %s, copy out: %d of 256 pixels came back", sync ? "synchronization validation" : "standard validation", what, same);
            Report(t);
        }
    }
    {
        // The read-back barrier left out, with synchronization validation on.
        FRG::Test::CanvasOptions o;
        o.synchronizationValidation = true;
        auto c = FRG::Test::MakeCanvas(o);
        IdMessages ids(*c);
        const Buffer down = MakeBuffer(*c, 1024u, VK_BUFFER_USAGE_TRANSFER_DST_BIT, MemoryUsage::HostCached);
        ClearMessages();
        auto ran = ImmediateSubmit(c->gpu.device, *c->pool, [&](VkCommandBuffer cb) { vkCmdFillBuffer(cb, down.Handle(), 0u, 1024u, 0x01020304u); });
        REQUIRE(ran);
        const auto* got = static_cast<const uint32_t*>(down.MappedData());
        int same = 0;
        for (uint32_t i = 0; i < 256u; ++i) same += got[i] == 0x01020304u;
        char t[200];
        std::snprintf(t, sizeof t, "synchronization validation: a fill read by the CPU with no read-back barrier: %d of 256 words arrived", same);
        Report(t);
    }
    // ----------------------------------------------------------------------------------- masks too narrow, for rendering
    {
        FRG::Test::CanvasOptions o;
        o.synchronizationValidation = true;
        o.depth = true;
        o.depthFormat = VK_FORMAT_D32_SFLOAT;
        auto c = FRG::Test::MakeCanvas(o);
        IdMessages ids(*c);
        const Image target = MakeImage(*c, std::move(ImageBuilder().SetExtent(16u, 16u).AddUsage(VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT)));
        for (const bool withRead : {true, false}) {
            ClearMessages();
            auto ran = ImmediateSubmit(c->gpu.device, *c->pool, [&](VkCommandBuffer cb) {
                if (withRead) TransitionImage(cb, target.Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
                else Barrier(cb, target.Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_PIPELINE_STAGE_2_NONE,
                             VK_ACCESS_2_NONE, VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT);
                VkRenderingAttachmentInfo ca{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
                ca.imageView = target.View(); ca.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
                ca.loadOp = VK_ATTACHMENT_LOAD_OP_LOAD; ca.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
                VkRenderingInfo ri{VK_STRUCTURE_TYPE_RENDERING_INFO};
                ri.renderArea = {{0, 0}, {16u, 16u}}; ri.layerCount = 1u; ri.colorAttachmentCount = 1u; ri.pColorAttachments = &ca;
                vkCmdBeginRendering(cb, &ri);
                vkCmdEndRendering(cb);
            });
            REQUIRE(ran);
            Report(withRead ? "UNDEFINED to COLOR_ATTACHMENT by TransitionImage (READ | WRITE), then rendering that loads it"
                            : "the same with COLOR_ATTACHMENT_WRITE only in the destination access");
        }
        // Depth written by a draw, then copied out: the barrier's source names the early tests only, or both.
        GraphicsPipelineBuilder pb;
        pb.AddShader(std::filesystem::path(kDir + "pos4.vert")).AddShader(std::filesystem::path(kDir + "white.frag"))
          .AddVertexBinding(0u, 16u).AddVertexAttribute(0u, 0u, VK_FORMAT_R32G32B32A32_SFLOAT, 0u).SetCullMode(CullMode::None)
          .AddColorAttachment(VK_FORMAT_R8G8B8A8_UNORM).SetDepthFormat(VK_FORMAT_D32_SFLOAT).SetDepthTest(true, VK_COMPARE_OP_ALWAYS);
        auto p = pb.Build(c->gpu.device);
        REQUIRE(p);
        const std::vector<float> tri{-1, -1, 0.5f, 1, 3, -1, 0.5f, 1, -1, 3, 0.5f, 1};
        const Buffer vb = FRG::Test::VertexBuffer(*c, tri);
        const Buffer down = MakeBuffer(*c, 1024u, VK_BUFFER_USAGE_TRANSFER_DST_BIT, MemoryUsage::HostCached);
        for (const bool both : {true, false}) {
            ClearMessages();
            auto ran = ImmediateSubmit(c->gpu.device, *c->pool, [&](VkCommandBuffer cb) {
                TransitionImage(cb, c->color, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
                TransitionImage(cb, c->depth, VK_IMAGE_ASPECT_DEPTH_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL);
                VkRenderingAttachmentInfo ca{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
                ca.imageView = c->colorView; ca.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL; ca.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; ca.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
                VkRenderingAttachmentInfo da{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
                da.imageView = c->depthView; da.imageLayout = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL; da.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; da.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
                da.clearValue.depthStencil = {1.0f, 0u};
                VkRenderingInfo ri{VK_STRUCTURE_TYPE_RENDERING_INFO};
                ri.renderArea = {{0, 0}, {16u, 16u}}; ri.layerCount = 1u; ri.colorAttachmentCount = 1u; ri.pColorAttachments = &ca; ri.pDepthAttachment = &da;
                vkCmdBeginRendering(cb, &ri);
                p->Bind(cb);
                const VkViewport vp{0.f, 0.f, 16.f, 16.f, 0.f, 1.f};
                const VkRect2D sc{{0, 0}, {16u, 16u}};
                vkCmdSetViewport(cb, 0u, 1u, &vp);
                vkCmdSetScissor(cb, 0u, 1u, &sc);
                const VkBuffer b = vb.Handle(); const VkDeviceSize zero = 0u;
                vkCmdBindVertexBuffers(cb, 0u, 1u, &b, &zero);
                vkCmdDraw(cb, 3u, 1u, 0u, 0u);
                vkCmdEndRendering(cb);
                if (both) TransitionImage(cb, c->depth, VK_IMAGE_ASPECT_DEPTH_BIT, VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
                else Barrier(cb, c->depth, VK_IMAGE_ASPECT_DEPTH_BIT, VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                             VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT, VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT, VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_READ_BIT);
                VkBufferImageCopy r = Region(16u);
                r.imageSubresource.aspectMask = VK_IMAGE_ASPECT_DEPTH_BIT;
                vkCmdCopyImageToBuffer(cb, c->depth, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, down.Handle(), 1u, &r);
            });
            REQUIRE(ran);
            ReportDetail(both ? "depth drawn, then DEPTH_ATTACHMENT to TRANSFER_SRC by TransitionImage (EARLY | LATE_FRAGMENT_TESTS), copied out"
                              : "the same with EARLY_FRAGMENT_TESTS only in the source stage");
        }
    }
    // ----------------------------------------------------------------------------------- the whole image, the right aspect
    {
        auto c = FRG::Test::MakeCanvas();
        IdMessages ids(*c);
        const Image mips = MakeImage(*c, std::move(ImageBuilder().SetExtent(16u, 16u).SetFullMipChain().AddUsage(VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT)));
        ClearMessages();
        auto ran = ImmediateSubmit(c->gpu.device, *c->pool, [&](VkCommandBuffer cb) {
            Barrier(cb, mips.Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_PIPELINE_STAGE_2_NONE, VK_ACCESS_2_NONE,
                    VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT, 1u);
            const VkClearColorValue red{{1.f, 0.f, 0.f, 1.f}};
            const VkImageSubresourceRange all{VK_IMAGE_ASPECT_COLOR_BIT, 0u, VK_REMAINING_MIP_LEVELS, 0u, 1u};
            vkCmdClearColorImage(cb, mips.Handle(), VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &red, 1u, &all);
        });
        char t[200];
        std::snprintf(t, sizeof t, "16 x 16 with 5 mip levels: level 0 only moved to TRANSFER_DST, then every level cleared (ImmediateSubmit returned %s)",
                      ran ? "success" : std::string(NameOf(ran.GetError().Code())).c_str());
        ReportDetail(t);
        const Image depth = MakeImage(*c, std::move(ImageBuilder().SetExtent(16u, 16u).SetFormat(VK_FORMAT_D32_SFLOAT).AddUsage(VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT)));
        ClearMessages();
        auto ran2 = ImmediateSubmit(c->gpu.device, *c->pool, [&](VkCommandBuffer cb) {
            Barrier(cb, depth.Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL, VK_PIPELINE_STAGE_2_NONE, VK_ACCESS_2_NONE,
                    VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT, VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT);
        });
        (void)ran2;
        ReportDetail("a D32_SFLOAT image moved through the COLOR aspect (nothing recorded after the barrier)");
    }
    // ----------------------------------------------------------------------------------- layers, and gl_Layer
    {
        auto c = FRG::Test::MakeCanvas(false, [](DeviceBuilder& b) { b.SetViewportIndexFromVertex(true); });
        IdMessages ids(*c);
        const Image layers = MakeImage(*c, std::move(ImageBuilder().SetExtent(16u, 16u).SetArrayLayers(2u).AddUsage(VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT)));
        std::printf("== a 16 x 16 image with 2 array layers: its view is a %s\n",
                    ViewTypeFor(ImageBuilder().SetExtent(16u, 16u).SetArrayLayers(2u).Desc()) == VK_IMAGE_VIEW_TYPE_2D_ARRAY ? "2D_ARRAY" : "something else");
        GraphicsPipelineBuilder pb;
        pb.AddShader(std::filesystem::path(kDir + "layer.vert")).AddShader(std::filesystem::path(kDir + "white.frag"))
          .AddVertexBinding(0u, 16u).AddVertexAttribute(0u, 0u, VK_FORMAT_R32G32B32A32_SFLOAT, 0u).SetCullMode(CullMode::None).AddColorAttachment(VK_FORMAT_R8G8B8A8_UNORM);
        auto p = pb.Build(c->gpu.device);
        REQUIRE(p);
        const std::vector<float> tri{-1, -1, 0.5f, 1, 0, -1, 0.5f, 1, -1, 0, 0.5f, 1};   // the top-left quarter
        const Buffer vb = FRG::Test::VertexBuffer(*c, tri);
        const Buffer down = MakeBuffer(*c, 2048u, VK_BUFFER_USAGE_TRANSFER_DST_BIT, MemoryUsage::HostCached);
        ClearMessages();
        auto ran = ImmediateSubmit(c->gpu.device, *c->pool, [&](VkCommandBuffer cb) {
            TransitionImage(cb, layers.Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
            VkRenderingAttachmentInfo ca{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
            ca.imageView = layers.View(); ca.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL; ca.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; ca.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
            ca.clearValue.color = {{0.f, 0.f, 0.f, 1.f}};
            VkRenderingInfo ri{VK_STRUCTURE_TYPE_RENDERING_INFO};
            ri.renderArea = {{0, 0}, {16u, 16u}}; ri.layerCount = 2u; ri.colorAttachmentCount = 1u; ri.pColorAttachments = &ca;
            vkCmdBeginRendering(cb, &ri);
            p->Bind(cb);
            const VkViewport vp{0.f, 0.f, 16.f, 16.f, 0.f, 1.f};
            const VkRect2D sc{{0, 0}, {16u, 16u}};
            vkCmdSetViewport(cb, 0u, 1u, &vp);
            vkCmdSetScissor(cb, 0u, 1u, &sc);
            const VkBuffer b = vb.Handle(); const VkDeviceSize zero = 0u;
            vkCmdBindVertexBuffers(cb, 0u, 1u, &b, &zero);
            vkCmdDraw(cb, 3u, 1u, 0u, 0u);
            vkCmdEndRendering(cb);
            TransitionImage(cb, layers.Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
            VkBufferImageCopy r[2] = {Region(16u, 0u), Region(16u, 1u)};
            r[1].bufferOffset = 1024u;
            vkCmdCopyImageToBuffer(cb, layers.Handle(), VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, down.Handle(), 2u, r);
            RecordHostReadBarrier(cb, VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
        });
        REQUIRE(ran);
        const auto* px = static_cast<const uint32_t*>(down.MappedData());
        for (uint32_t layer = 0; layer < 2u; ++layer) {
            std::printf("== a triangle drawn with gl_Layer = 1 into both layers' rendering: layer %u\n", layer);
            for (uint32_t y = 0; y < 16u; ++y) {
                std::string row = "  ";
                for (uint32_t x = 0; x < 16u; ++x) { row += (px[layer * 256u + y * 16u + x] & 0xFFu) ? '#' : '.'; row += ' '; }
                std::printf("%s\n", row.c_str());
            }
        }
        Report("that draw");
    }
    // ----------------------------------------------------------------------------------- samplers and anisotropy
    for (const bool feature : {false, true}) {
        auto c = FRG::Test::MakeCanvas(false, [&](DeviceBuilder& b) { if (feature) b.AddExtensionStruct(&aniso); });
        IdMessages ids(*c);
        const float limit = c->gpu.device.Properties().limits.maxSamplerAnisotropy;
        for (const float a : {limit, limit + 1.0f}) {
            if (!feature && a > limit) continue;
            const VkSamplerCreateInfo ci = MakeSamplerCreateInfo(SamplerBuilder().SetAnisotropy(a).Desc());
            ClearMessages();
            VkSampler s = VK_NULL_HANDLE;
            const VkResult r = vkCreateSampler(c->gpu.device.Handle(), &ci, nullptr, &s);
            char t[200];
            std::snprintf(t, sizeof t, "a sampler with anisotropy %g, by hand, on a device %s samplerAnisotropy: vkCreateSampler returned %d, %s", double(a),
                          feature ? "with" : "without", int(r), s ? "a sampler" : "no sampler");
            Report(t);
            vkDestroySampler(c->gpu.device.Handle(), s, nullptr);
            auto built = SamplerBuilder().SetAnisotropy(a).Build(c->gpu.device);
            std::printf("== the framework's SamplerBuilder::Build of it\n");
            const std::string text = built ? std::string("built") : built.GetError().Detail();
            size_t at = 0;
            while (at < text.size()) { const size_t nl = text.find('\n', at); std::printf("  %s\n", text.substr(at, nl == std::string::npos ? std::string::npos : nl - at).c_str()); if (nl == std::string::npos) break; at = nl + 1; }
            ClearMessages();
        }
    }
    // ----------------------------------------------------------------------------------- UNDEFINED, for an image used before
    {
        FRG::Test::CanvasOptions o;
        o.synchronizationValidation = true;
        auto c = FRG::Test::MakeCanvas(o);
        IdMessages ids(*c);
        const Image target = MakeImage(*c, std::move(ImageBuilder().SetExtent(16u, 16u).AddUsage(VK_IMAGE_USAGE_TRANSFER_DST_BIT)));
        ClearMessages();
        auto ran = ImmediateSubmit(c->gpu.device, *c->pool, [&](VkCommandBuffer cb) {
            const VkClearColorValue red{{1.f, 0.f, 0.f, 1.f}};
            const VkImageSubresourceRange all{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
            for (int frame = 0; frame < 2; ++frame) {
                TransitionImage(cb, target.Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
                vkCmdClearColorImage(cb, target.Handle(), VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &red, 1u, &all);
            }
        });
        REQUIRE(ran);
        ReportDetail("synchronization validation: twice, TransitionImage from UNDEFINED to TRANSFER_DST and a clear, in one command buffer");
    }
    // ----------------------------------------------------------------------------------- the same creates under the tests' messenger
    for (const bool feature : {false, true}) {
        // As the tests run: StopReportedCalls left on, so the layer skips a call it reports as an error.
        auto c = FRG::Test::MakeCanvas(false, [&](DeviceBuilder& b) { if (feature) b.AddExtensionStruct(&aniso); });
        IdMessages ids(*c, false);
        const float limit = c->gpu.device.Properties().limits.maxSamplerAnisotropy;
        const float a = feature ? limit + 1.0f : limit;
        const VkSamplerCreateInfo ci = MakeSamplerCreateInfo(SamplerBuilder().SetAnisotropy(a).Desc());
        ClearMessages();
        VkSampler s = VK_NULL_HANDLE;
        const VkResult r = vkCreateSampler(c->gpu.device.Handle(), &ci, nullptr, &s);
        char t[220];
        std::snprintf(t, sizeof t, "with the tests' call-stopping messenger on: a sampler with anisotropy %g on a device %s samplerAnisotropy: vkCreateSampler returned %d, %s",
                      double(a), feature ? "with" : "without", int(r), s ? "a sampler" : "no sampler");
        Report(t);
        vkDestroySampler(c->gpu.device.Handle(), s, nullptr);
        if (!feature) {
            ImageBuilder b;
            b.SetExtent(16u, 16u).AddUsage(VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT);
            const Image copyOnly = MakeImage(*c, std::move(b));
            ImageBuilder d;
            d.SetExtent(16u, 16u).AddUsage(VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT);
            const VkImageViewCreateInfo vi = MakeImageViewCreateInfo(d.Desc(), copyOnly.Handle());
            ClearMessages();
            VkImageView v = VK_NULL_HANDLE;
            const VkResult rv = vkCreateImageView(c->gpu.device.Handle(), &vi, nullptr, &v);
            std::snprintf(t, sizeof t, "with the tests' call-stopping messenger on: a view of a copy-only image: vkCreateImageView returned %d, %s",
                          int(rv), v ? "a view" : "no view");
            Report(t);
            vkDestroyImageView(c->gpu.device.Handle(), v, nullptr);
        }
    }
    {
        // Step 5's case again, submitted by hand, for what vkQueueSubmit2 itself returns: ImmediateSubmit's FRG_CHECK returns
        // ValidationFailed for a call during which the layer reported an error, whatever the call returned.
        auto c = FRG::Test::MakeCanvas();
        IdMessages ids(*c);
        const Image mips = MakeImage(*c, std::move(ImageBuilder().SetExtent(16u, 16u).SetFullMipChain().AddUsage(VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT)));
        auto cb = c->pool->AllocatePrimary();
        REQUIRE(cb);
        ClearMessages();
        VkCommandBufferBeginInfo bi{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
        bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
        REQUIRE(vkBeginCommandBuffer(*cb, &bi) == VK_SUCCESS);
        Barrier(*cb, mips.Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_PIPELINE_STAGE_2_NONE, VK_ACCESS_2_NONE,
                VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT, 1u);
        const VkClearColorValue red{{1.f, 0.f, 0.f, 1.f}};
        const VkImageSubresourceRange all{VK_IMAGE_ASPECT_COLOR_BIT, 0u, VK_REMAINING_MIP_LEVELS, 0u, 1u};
        vkCmdClearColorImage(*cb, mips.Handle(), VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &red, 1u, &all);
        REQUIRE(vkEndCommandBuffer(*cb) == VK_SUCCESS);
        VkCommandBufferSubmitInfo cbi{VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO};
        cbi.commandBuffer = *cb;
        VkSubmitInfo2 si{VK_STRUCTURE_TYPE_SUBMIT_INFO_2};
        si.commandBufferInfoCount = 1u;
        si.pCommandBufferInfos = &cbi;
        const VkResult r = vkQueueSubmit2(c->gpu.device.GraphicsQueue().Handle(), 1u, &si, VK_NULL_HANDLE);
        const VkResult w = vkQueueWaitIdle(c->gpu.device.GraphicsQueue().Handle());
        char t[200];
        std::snprintf(t, sizeof t, "the same, submitted by hand: vkQueueSubmit2 returned %d, then vkQueueWaitIdle returned %d", int(r), int(w));
        ReportDetail(t);
    }
    {
        // Which validation layer said what is above (the page names it beside the layer's words).
        uint32_t layerCount = 0u;
        vkEnumerateInstanceLayerProperties(&layerCount, nullptr);
        std::vector<VkLayerProperties> found(layerCount);
        vkEnumerateInstanceLayerProperties(&layerCount, found.data());
        for (const VkLayerProperties& l : found)
            if (std::string(l.layerName) == "VK_LAYER_KHRONOS_validation")
                std::printf("== the validation layer: %s %u.%u.%u\n", l.layerName, VK_API_VERSION_MAJOR(l.specVersion),
                            VK_API_VERSION_MINOR(l.specVersion), VK_API_VERSION_PATCH(l.specVersion));
    }
    if (gFull) std::fclose(gFull);
}
