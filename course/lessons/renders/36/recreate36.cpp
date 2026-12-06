// Lesson 36, Step 18: Recreate with and without its wait for idle, on the course's GPU, built against the reference
// engine (recreate.py builds it twice: as it is, and with Recreate's WaitIdle taken out). Three frames, Recreate(96 x 72),
// three frames, as the test "Recreate gives a swapchain of the new size, and frames go on" runs them, under the
// validation layer; then every validation message by its VUID, with the call it came from.
#include "TestSupport.hpp"
#include "GpuKit.hpp"
#include "layerids.hpp"   // the layer's message IDs, from a messenger of the program's own
#include <Presentation/Swapchain.hpp>
#include <Devices/Instance.hpp>
#include <Devices/Device.hpp>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>
using namespace FRG::Core;
using namespace FRG::Devices;
using namespace FRG::GpuMemory;
using namespace FRG::Presentation;

namespace {
std::shared_ptr<MemorySink> gSink;

// Every validation error since the last call, by the layer's own ID for it (pMessageIdName), with the call it came
// from; the same one again counted, not repeated. "nothing" if there was none.
void Report()
{
    struct Line { std::string key; int count; };
    std::vector<Line> lines;
    for (const auto& m : m36::Messages()) {
        std::string key = m.id;
        if (!m.call.empty()) key += ", in " + m.call;
        bool found = false;
        for (Line& l : lines) if (l.key == key) { ++l.count; found = true; }
        if (!found) lines.push_back({key, 1});
    }
    for (const Line& l : lines)
        std::printf("  validation: %s%s\n", l.key.c_str(), l.count == 1 ? "" : (", " + std::to_string(l.count) + " times").c_str());
    if (lines.empty()) std::printf("  validation: nothing\n");
    gSink->Clear();
    m36::Messages().clear();
}

// One frame, cleared to red, as the test's Frame() does it (no depth attachment drawn: the clear of colour is enough).
bool Frame(Swapchain& sc)
{
    auto f = sc.BeginFrame();
    if (!f) return false;
    VkRenderingAttachmentInfo ca{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
    ca.imageView = f->colorView; ca.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    ca.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; ca.storeOp = VK_ATTACHMENT_STORE_OP_STORE; ca.clearValue.color = {{1.f, 0.f, 0.f, 1.f}};
    VkRenderingInfo ri{VK_STRUCTURE_TYPE_RENDERING_INFO};
    ri.renderArea = {{0, 0}, f->extent}; ri.layerCount = 1u; ri.colorAttachmentCount = 1u; ri.pColorAttachments = &ca;
    vkCmdBeginRendering(f->commandBuffer, &ri);
    vkCmdEndRendering(f->commandBuffer);
    return bool(sc.EndFrame(*f));
}
} // namespace

TEST_CASE("Lesson 36, Step 18: Recreate's wait")
{
    FRG_REQUIRE_GPU();
    gSink = std::make_shared<MemorySink>();
    Log::AddSink(gSink);
    static m36::ShaderAccessSetting kShaderAccesses;   // as the course's surface tests set the layer
    auto i = InstanceBuilder().SetApplicationName("recreate36").SetValidation(true)
                 .AddRequiredExtension(VK_KHR_SURFACE_EXTENSION_NAME).AddRequiredExtension(VK_KHR_WIN32_SURFACE_EXTENSION_NAME)
                 .AddExtensionStruct(&kShaderAccesses.info).Build();
    REQUIRE(i);
    m36::IdMessenger ids(i->Handle());
    REQUIRE(ids.Ok());
    m36::Window window(i->Handle(), L"recreate36");   // as the tests' window: 320 x 240, with its surface
    REQUIRE(window.surface != VK_NULL_HANDLE);
    const VkSurfaceKHR raw = window.surface;
    auto surface = Surface::Adopt(*i, raw);
    REQUIRE(surface);
    auto d = DeviceBuilder().SetSurface(raw).AddRequiredExtension(VK_KHR_SWAPCHAIN_EXTENSION_NAME).Build(*i);
    REQUIRE(d);
    auto allocator = MemoryAllocator::Create(*d);
    REQUIRE(allocator);
    {
        auto sc = SwapchainBuilder().SetExtent(160u, 120u).SetFormat(VK_FORMAT_B8G8R8A8_UNORM).Build(*d, *allocator, *surface);
        REQUIRE(sc);
        gSink->Clear();
        m36::Messages().clear();
        int ok = 0;
        for (int k = 0; k < 3; ++k) ok += Frame(*sc) ? 1 : 0;
        const auto rec = sc->Recreate({96u, 72u});
        for (int k = 0; k < 3; ++k) ok += Frame(*sc) ? 1 : 0;
        (void)d->WaitIdle();
        const char* label = std::getenv("FRG_R36_LABEL");
        std::printf("== %s: 3 frames, Recreate(96 x 72), 3 frames\n", label ? label : "Recreate as it is");
        std::printf("  Recreate %s; extent %u x %u; %d of 6 frames succeeded\n", rec ? "succeeded" : "failed",
                    sc->Extent().width, sc->Extent().height, ok);
        Report();
    }
}
