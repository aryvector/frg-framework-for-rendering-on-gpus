// Lesson 37's measurements on the course's GPU: a model of a render-finished semaphore kept per frame slot; per-frame
// data in one shared buffer against one per slot; a render target shared by the frames in flight against one per slot,
// under synchronization validation; and how long the CPU waits for its slot with 1, 2 and 3 frames in flight. Every
// frame loop here has no swapchain: this machine's Vulkan offers no surface without a window (no
// VK_EXT_headless_surface), and this program opens no window.
// It needs the reference engine, which is not in your copy; its output is make.out.
#include "TestSupport.hpp"
#include "GpuKit.hpp"
#include <Resources/Buffer.hpp>
#include <Commands/Command.hpp>
#include <Sync/Sync.hpp>
#include <Devices/Device.hpp>
#include <Presentation/FrameRing.hpp>
#include <Resources/Image.hpp>
#include <Devices/Instance.hpp>
#include <GpuMemory/MemoryAllocator.hpp>
#include <cctype>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <optional>
#include <string>
#include <thread>
#include <vector>
using namespace FRG::Core;
using namespace FRG::Devices;
using namespace FRG::GpuMemory;
using namespace FRG::Resources;
using namespace FRG::Commands;
using namespace FRG::Sync;
using namespace FRG::Presentation;

namespace {
std::shared_ptr<MemorySink> gSink;

std::string WithoutHandles(std::string s)
{
    for (size_t at = s.find(" 0x"); at != std::string::npos; at = s.find(" 0x", at)) {
        size_t end = at + 3;
        while (end < s.size() && std::isxdigit(static_cast<unsigned char>(s[end]))) ++end;
        s.erase(at, end - at);
    }
    return s;
}

// Every validation message since the last call, by VUID or hazard name, with the call it came from, the same message
// in a row counted once; or "nothing". Layer 1.4.357's text starts "vkCall(): ": a hazard says "<KIND> hazard
// detected." and then, in a sentence, what it found (printed without the objects' handles); another message is keyed
// by the VUID in the specification link it quotes, or, with none, by its first 100 characters.
void ReportValidation()
{
    std::vector<std::pair<std::string, int>> lines;
    for (const auto& r : gSink->Records()) {
        if (r.category != "Validation") continue;
        const std::string& m = r.message;
        std::string key, more;
        const std::string call = m.rfind("vk", 0) == 0 && m.find("(): ") != std::string::npos ? m.substr(0, m.find("(): ") + 2) : "";
        const auto hazard = m.find(" hazard detected.");
        if (hazard != std::string::npos) {
            const auto kindAt = m.rfind(' ', hazard - 1) + 1;
            std::string kind = m.substr(kindAt, hazard - kindAt);
            for (char& c : kind) if (c == '_') c = '-';
            key = "SYNC-HAZARD-" + kind;
            const auto from = hazard + std::strlen(" hazard detected. ");
            auto to = m.find_first_of("\n", from);
            if (to == std::string::npos) to = m.size();
            if (from < m.size()) more = "\n    the layer: " + WithoutHandles(m.substr(from, to - from));
        } else if (const auto v = m.find("#VUID-"); v != std::string::npos) {
            key = m.substr(v + 1, m.find_first_of(")\n ", v) - v - 1);
        } else {
            key = "(no id) " + WithoutHandles(m.substr(0, 100));
        }
        if (!call.empty()) key += ", in " + call;
        if (!lines.empty() && lines.back().first.rfind(key, 0) == 0) { ++lines.back().second; continue; }
        lines.push_back({key + more, 1});
    }
    for (const auto& [key, n] : lines)
        std::printf("  validation: %s%s\n", key.c_str(), n == 1 ? "" : (", " + std::to_string(n) + " times").c_str());
    if (lines.empty()) std::printf("  validation: nothing\n");
    gSink->Clear();
}

// An instance (the validation layer with synchronization validation, if asked), a device with no surface, an
// allocator: what every part below draws with.
struct Rig {
    std::optional<Instance> instance;
    std::optional<Device> device;
    std::optional<MemoryAllocator> allocator;
    explicit Rig(bool sync)
    {
        static VkValidationFeatureEnableEXT kSync = VK_VALIDATION_FEATURE_ENABLE_SYNCHRONIZATION_VALIDATION_EXT;
        VkValidationFeaturesEXT features{VK_STRUCTURE_TYPE_VALIDATION_FEATURES_EXT};
        features.enabledValidationFeatureCount = 1u; features.pEnabledValidationFeatures = &kSync;
        InstanceBuilder ib;
        ib.SetApplicationName("measure37").SetValidation(sync);
        if (sync) ib.AddOptionalExtension("VK_EXT_validation_features").AddExtensionStruct(&features);
        auto i = ib.Build();
        REQUIRE(i);
        instance.emplace(std::move(i).Value());
        auto d = DeviceBuilder().SetPresentRequired(false).Build(*instance);
        REQUIRE(d);
        device.emplace(std::move(d).Value());
        auto a = MemoryAllocator::Create(*device);
        REQUIRE(a);
        allocator.emplace(std::move(a).Value());
    }
    ~Rig() { if (device) (void)device->WaitIdle(); allocator.reset(); device.reset(); instance.reset(); }
    Image Target(uint32_t size, VkImageUsageFlags usage) const
    {
        auto im = ImageBuilder().SetExtent(size, size).SetFormat(VK_FORMAT_R8G8B8A8_UNORM).AddUsage(usage)
                      .Build(*device, const_cast<MemoryAllocator&>(*allocator));
        REQUIRE(im);
        return std::move(im).Value();
    }
};

// GPU work that takes a while: `count` clears of a whole image, in TRANSFER_DST_OPTIMAL, moved there from UNDEFINED
// at the start of each frame: the image is the slot's own, so the slot's fence orders its reuse.
void Busy(VkCommandBuffer c, VkImage image, int count)
{
    TransitionImage(c, image, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    const VkImageSubresourceRange range{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
    for (int k = 0; k < count; ++k) {
        const VkClearColorValue v{{float(k % 2), 0.f, 0.f, 1.f}};
        vkCmdClearColorImage(c, image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &v, 1u, &range);
        if (k + 1 < count) TransitionImage(c, image, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                                           VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    }
}

// Clears `target` in one rendering, after the barrier `from` names (UNDEFINED, or the layout it is really in).
void Draw(VkCommandBuffer c, VkImage target, VkImageView view, VkImageLayout from)
{
    TransitionImage(c, target, VK_IMAGE_ASPECT_COLOR_BIT, from, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
    VkRenderingAttachmentInfo ca{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
    ca.imageView = view; ca.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    ca.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; ca.storeOp = VK_ATTACHMENT_STORE_OP_STORE; ca.clearValue.color = {{0.f, 0.f, 1.f, 1.f}};
    VkRenderingInfo ri{VK_STRUCTURE_TYPE_RENDERING_INFO};
    ri.renderArea = {{0, 0}, {256u, 256u}}; ri.layerCount = 1u; ri.colorAttachmentCount = 1u; ri.pColorAttachments = &ca;
    vkCmdBeginRendering(c, &ri);
    vkCmdEndRendering(c);
}

double Ms(std::chrono::steady_clock::duration d) { return std::chrono::duration<double, std::milli>(d).count(); }
// A frame loop with no swapchain, as a test harness or an offscreen renderer runs one: a command pool, a command
// buffer, a fence (made signalled) and a busy image per slot, the slots taken in turn by a FrameRing. Run waits for
// the slot's fence (timed, into ring), resets it and the pool, spins `cpuMs` of CPU work, records with `record`, and
// submits with the fence. A submit that fails stops the loop, and `stopped` says which and how. It returns the whole
// run's time, in milliseconds.
struct Offscreen {
    const Rig& rig;
    FrameRing ring;
    std::vector<CommandPool> pools;
    std::vector<VkCommandBuffer> buffers;
    std::vector<Fence> fences;
    std::vector<Image> busy;
    std::string stopped;
    Offscreen(const Rig& r, uint32_t slots) : rig(r), ring(slots)
    {
        for (uint32_t s = 0; s < slots; ++s) {
            CommandPoolDesc pd; pd.queueFamily = rig.device->GraphicsQueue().FamilyIndex(); pd.flags = VK_COMMAND_POOL_CREATE_TRANSIENT_BIT;
            auto pool = CommandPool::Create(*rig.device, pd);
            REQUIRE(pool);
            auto cb = pool->AllocatePrimary();
            REQUIRE(cb);
            FenceDesc fd; fd.signalled = true;
            auto fence = Fence::Create(*rig.device, fd);
            REQUIRE(fence);
            pools.push_back(std::move(pool).Value()); buffers.push_back(*cb); fences.push_back(std::move(fence).Value());
            busy.push_back(rig.Target(1024u, VK_IMAGE_USAGE_TRANSFER_DST_BIT));
        }
    }
    template <typename Record> double Run(uint32_t frames, Record record, double cpuMs)
    {
        const auto start = std::chrono::steady_clock::now();
        for (uint32_t k = 0; k < frames; ++k) {
            const uint32_t slot = ring.SlotFor(k);
            const auto before = std::chrono::steady_clock::now();
            REQUIRE(fences[slot].Wait());
            if (!ring.IsFirstUseOfSlot(k))   // the first frames' fences start signalled: nothing to wait for, not counted
                ring.RecordWait(uint64_t(std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now() - before).count()));
            REQUIRE(fences[slot].Reset());
            REQUIRE(pools[slot].Reset());
            const auto spin = std::chrono::steady_clock::now();
            while (Ms(std::chrono::steady_clock::now() - spin) < cpuMs) {}   // the CPU's own work for the frame
            VkCommandBufferBeginInfo bi{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
            bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
            REQUIRE(vkBeginCommandBuffer(buffers[slot], &bi) == VK_SUCCESS);
            record(k, slot, buffers[slot]);
            REQUIRE(vkEndCommandBuffer(buffers[slot]) == VK_SUCCESS);
            VkCommandBufferSubmitInfo ci{VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO}; ci.commandBuffer = buffers[slot];
            VkSubmitInfo2 si{VK_STRUCTURE_TYPE_SUBMIT_INFO_2}; si.commandBufferInfoCount = 1u; si.pCommandBufferInfos = &ci;
            if (auto sent = rig.device->GraphicsQueue().Submit(si, fences[slot].Handle()); !sent) {   // the run stops there
                stopped = "  the submit of frame " + std::to_string(k) + " returned " + std::string(NameOf(sent.GetError().Code())) + "\n";
                break;
            }
        }
        REQUIRE(rig.device->WaitIdle());
        return Ms(std::chrono::steady_clock::now() - start);
    }
};

// The two loads the timings use: CPU milliseconds and clears a frame. FRG_M37_LOADS="8:12,2:40" sets them for a trial.
struct Load { double cpuMs; int clears; };
std::vector<Load> Loads()
{
    std::vector<Load> loads{{8.0, 12}, {2.0, 40}};
    if (const char* text = std::getenv("FRG_M37_LOADS")) {
        loads.clear();
        for (std::string s = text; !s.empty();) {
            const auto comma = s.find(',');
            const std::string one = s.substr(0, comma);
            loads.push_back({std::atof(one.c_str()), std::atoi(one.substr(one.find(':') + 1).c_str())});
            s = comma == std::string::npos ? "" : s.substr(comma + 1);
        }
    }
    return loads;
}
} // namespace

TEST_CASE("Lesson 37 measurements")
{
    FRG_REQUIRE_GPU();
    gSink = std::make_shared<MemorySink>();
    Log::AddSink(gSink);

    const char* part = std::getenv("FRG_M37_PART");
    const std::string only = part ? part : "";

    // ---- a model, not a GPU run: images assumed to come back in turn, 0 1 2 0 1 2 ..., with 2 frame slots and the
    // render-finished semaphore kept per slot. A present is known finished once its image has been acquired again.
    if (only.empty()) {
        const FrameRing ring{2u};
        constexpr uint32_t kImages = 3u;
        std::printf("== a model: 2 slots, 3 images acquired in turn, a render-finished semaphore per slot\n");
        int lastImage[2] = {-1, -1};          // the image each slot's semaphore was last presented with
        uint64_t presentedAt[2] = {0, 0};     // and at which frame
        std::vector<uint64_t> acquiredAt(kImages, UINT64_MAX);   // the last frame that acquired each image
        for (uint64_t k = 0; k < 8u; ++k) {
            const uint32_t slot = ring.SlotFor(k), image = uint32_t(k % kImages);
            acquiredAt[image] = k;
            std::string verdict;
            if (lastImage[slot] < 0) verdict = "first use: free";
            else {
                const bool back = acquiredAt[uint32_t(lastImage[slot])] > presentedAt[slot];
                verdict = "last presented with image " + std::to_string(lastImage[slot]) + " at frame " +
                          std::to_string(presentedAt[slot]) + (back ? "; image back: free" : "; not back yet: TOO EARLY");
            }
            std::printf("  frame %llu: slot %u, image %u; signals semaphore %u: %s\n", (unsigned long long)k, slot, image, slot,
                        verdict.c_str());
            lastImage[slot] = int(image); presentedAt[slot] = k;
        }
    }

    // ---- per-frame data, in a frame loop with no swapchain (Offscreen, above): the CPU writes the frame number into
    // one shared buffer, or into the slot's own, after waiting for the slot; the frame's GPU work first takes a while
    // (Busy), then copies the number into that frame's own result.
    if (only.empty() || only == "data") {
        const bool sync = std::getenv("FRG_M37_DATA_SYNC") != nullptr;
        Rig rig(sync);
        gSink->Clear();
        for (const bool perSlot : {false, true}) {
            constexpr uint32_t kFrames = 16u;
            std::vector<Buffer> data;
            for (uint32_t s = 0; s < (perSlot ? 2u : 1u); ++s) {
                auto buf = BufferBuilder().SetSize(4u).AddUsage(VK_BUFFER_USAGE_TRANSFER_SRC_BIT).SetMemory(MemoryUsage::HostVisible)
                               .Build(*rig.device, *rig.allocator);
                REQUIRE(buf);
                data.push_back(std::move(buf).Value());
            }
            auto results = BufferBuilder().SetSize(4u * kFrames).AddUsage(VK_BUFFER_USAGE_TRANSFER_DST_BIT)
                               .SetMemory(MemoryUsage::HostCached).Build(*rig.device, *rig.allocator);
            REQUIRE(results);
            Offscreen loop(rig, 2u);
            loop.Run(kFrames, [&](uint32_t k, uint32_t slot, VkCommandBuffer c) {
                Buffer& mine = data[perSlot ? slot : 0u];
                std::memcpy(mine.MappedData(), &k, 4u);                  // this frame's data, written by the CPU
                REQUIRE(mine.Flush());
                Busy(c, loop.busy[slot].Handle(), 12);
                VkBufferCopy region{0u, 4u * k, 4u};
                vkCmdCopyBuffer(c, mine.Handle(), results->Handle(), 1u, &region);
                RecordHostReadBarrier(c, VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
            }, 0.0);
            REQUIRE(results->Invalidate());
            const auto* got = static_cast<const uint32_t*>(results->MappedData());
            std::string seen;
            uint32_t wrong = 0u;
            for (uint32_t k = 0; k < kFrames; ++k) { seen += std::to_string(got[k]) + " "; wrong += got[k] != k ? 1u : 0u; }
            std::printf("== %u frames, 2 slots, no swapchain; the CPU writes the frame number into %s%s\n", kFrames,
                        perSlot ? "the slot's own buffer" : "one shared buffer", sync ? "; synchronization validation on" : "");
            std::printf("  what each frame's copy read: %s\n  frames that read another frame's number: %u of %u\n", seen.c_str(),
                        wrong, kFrames);
            if (sync) ReportValidation();
        }
    }

    // ---- a render target: shared by the frames in flight, or one per slot; moved from UNDEFINED each frame, or from
    // the layout it is really in. Synchronization validation on. The loop stops at the first submit that fails.
    if (only.empty() || only == "target") {
        Rig rig(true);
        struct Way { const char* what; bool perSlot; bool realLayout; };
        for (const Way w : {Way{"one target shared by both slots, moved from UNDEFINED each frame", false, false},
                            Way{"one target shared by both slots, moved from the layout it is in", false, true},
                            Way{"one target per slot, moved from UNDEFINED each frame", true, false}}) {
            std::vector<Image> targets;
            for (int s = 0; s < (w.perSlot ? 2 : 1); ++s) targets.push_back(rig.Target(256u, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT));
            std::vector<bool> used(targets.size(), false);
            Offscreen loop(rig, 2u);
            gSink->Clear();
            loop.Run(8u, [&](uint32_t, uint32_t slot, VkCommandBuffer c) {
                const size_t t = w.perSlot ? slot : 0u;
                const VkImageLayout from = (w.realLayout && used[t]) ? VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL : VK_IMAGE_LAYOUT_UNDEFINED;
                Draw(c, targets[t].Handle(), targets[t].View(), from);
                used[t] = true;
            }, 0.0);
            std::printf("== 8 frames, 2 slots: %s\n%s", w.what, loop.stopped.empty() ? "  every submit succeeded\n" : loop.stopped.c_str());
            ReportValidation();
        }
    }

    // ---- how long the CPU waits for its slot, with 1, 2 and 3 frames in flight. Each frame has CPU work (a busy
    // loop) and GPU work (Busy, clears of a 1024 x 1024 image). No validation, so as not to time it.
    if (only.empty() || only == "wait") {
        Rig rig(false);
        std::printf("== the CPU: %u hardware threads; the GPU, %s, runs its work on them too\n",
                    std::thread::hardware_concurrency(), rig.device->Properties().deviceName);
        for (const Load load : Loads()) {
            for (const uint32_t slots : {1u, 2u, 3u}) {
                std::string frameMs, waitMs;     // three runs of 30 frames each: on this GPU the times vary from run to run
                for (int run = 0; run < 3; ++run) {
                    Offscreen loop(rig, slots);
                    constexpr uint32_t kFrames = 30u;
                    const double total = loop.Run(kFrames, [&](uint32_t, uint32_t slot, VkCommandBuffer c) {
                        Busy(c, loop.busy[slot].Handle(), load.clears);
                    }, load.cpuMs);
                    char t[64];
                    std::snprintf(t, sizeof t, "%s%.1f", run ? ", " : "", total / kFrames); frameMs += t;
                    std::snprintf(t, sizeof t, "%s%.1f", run ? ", " : "", loop.ring.MeanWaitNs() / 1e6); waitMs += t;
                }
                std::printf("== no swapchain, %u frame%s in flight, CPU %.0f ms and %d clears a frame, 3 runs\n", slots,
                            slots == 1u ? "" : "s", load.cpuMs, load.clears);
                std::printf("  ms a frame: %s; the slot's fence waited, mean ms: %s\n", frameMs.c_str(), waitMs.c_str());
            }
        }
    }
}
