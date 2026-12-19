// Lesson 82's traces, each with a check for every state its comments claim (maintainer/tools/traces.py 82 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. Wrong versions: renders/variants.py, each one
// change to the lesson's answer file (answer/src/Commands/IndirectCommands.cpp), which is linked first, so the answer's
// definitions are what runs.
// Step 7 runs on this machine's lavapipe (llvmpipe (LLVM 21.1.7, 256 bits)) with validation layer 1.4.357, through the
// engine's own Instance and Device. Steps 8 and 9 are arithmetic: no GPU.
#include <Commands/IndirectCommands.hpp>
#include <Core/Result.hpp>
#include <Devices/Device.hpp>
#include <Devices/Instance.hpp>
#include <vulkan/vulkan.h>
#include "trace_support.hpp"

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <string>
#include <utility>
#include <vector>

using namespace FRG::Core;
using namespace FRG::Commands;
using namespace FRG::Devices;

namespace
{
// The course's GPU through the engine: an instance with validation, and a device.
struct Gpu
{
    Instance instance;
    Device device;
};
Gpu& G()
{
    static std::unique_ptr<Gpu> g = [] {
        auto instance = InstanceBuilder().SetApplicationName("lesson 82 traces").SetValidation(true).Build();
        if (!instance) { std::printf("no instance: %s\n", instance.GetError().Detail().c_str()); std::exit(2); }
        auto device = DeviceBuilder().SetPresentRequired(false).Build(*instance);
        if (!device) { std::printf("no device: %s\n", device.GetError().Detail().c_str()); std::exit(2); }
        return std::unique_ptr<Gpu>(new Gpu{std::move(instance).Value(), std::move(device).Value()});
    }();
    return *g;
}
bool EndsWith(const std::string& text, const std::string& end)
{
    return text.size() >= end.size() && text.compare(text.size() - end.size(), end.size(), end) == 0;
}
bool Has(const std::string& text, const char* part) { return text.find(part) != std::string::npos; }
} // namespace

// ---- Steps 1 to 3: the page's arithmetic (Step 1's offset and stride; renders/make.out's numbers)

TRACE(byhand_steps2to3)
{
    // Step 1: at an offset of 8, command 0 is bytes 8 to 23; at a stride of 16, command 2 starts at 8 + 2 x 16 = 40,
    // where the bytes of three commands minus the last one's 16 end.
    CHECK(IndirectBytesNeeded(8u, 1u, 16u, 16u) == 24u && 8u + 2u * 16u == 40u && IndirectBytesNeeded(8u, 3u, 16u, 16u) - 16u == 40u);
    // Step 2: 15 of the 16 commands have a first instance that is not 0 (commands 1 to 15).
    std::vector<VkDrawIndirectCommand> c = BuildSelfIdentifyingDraws(16u, 6u);
    uint32_t notZero = 0u;
    for (const VkDrawIndirectCommand& d : c) notZero += d.firstInstance != 0u ? 1u : 0u;
    CHECK(notZero == 15u);
    // Step 3: 240 bytes hold 15 whole commands of 16 bytes; at an offset of 2, 256 bytes hold 15 (2 + 15 x 16 = 242),
    // not 16 (2 + 16 x 16 = 258); 300 bytes hold 15 indexed commands of 20 (16 need 320).
    CHECK(240u / 16u == 15u && 2u + 15u * 16u <= 256u && 2u + 16u * 16u > 256u && 300u / 20u == 15u && 16u * 20u == 320u);
}

// ---- Step 7

TRACE(step7)
{
    const Device& device = G().device;   //~
    IndirectLimits gpu = QueryIndirectLimits(device.PhysicalHandle());   // gpu: true, true, 4294967295
    CHECK(gpu.multiDrawIndirect && gpu.drawIndirectFirstInstance && gpu.maxDrawIndirectCount == 4294967295u);
    WRONG("multi_from_first", gpu.multiDrawIndirect && gpu.drawIndirectFirstInstance && gpu.maxDrawIndirectCount == 4294967295u);
    WRONG("max_one", gpu.multiDrawIndirect && gpu.drawIndirectFirstInstance && gpu.maxDrawIndirectCount == 1u);
    IndirectLimits made = gpu;                          // made: a copy, for a device made from this GPU
    CHECK(made.multiDrawIndirect && made.drawIndirectFirstInstance && made.maxDrawIndirectCount == 4294967295u);
    made.drawIndirectFirstInstance = false;             // made: true, false, 4294967295: the device was made without it
    CHECK(made.multiDrawIndirect && !made.drawIndirectFirstInstance && made.maxDrawIndirectCount == 4294967295u);
}

// ---- Step 8

TRACE(step8)
{
    IndirectLimits gpu{true, true, 4294967295u};                         // the course's GPU (Step 7)
    VkBufferUsageFlags usage = VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT;     // an indirect buffer's usage
    std::vector<std::string> a = ValidateIndirectDraw(256u, usage, 0u, 16u, 16u, 16u, gpu);   // a: empty
    CHECK(a.empty());
    WRONG("size_strict", a.size() == 1u && EndsWith(a[0], "(VUID-vkCmdDrawIndirect-drawCount-00488)"));
    WRONG("stride_20", a.size() == 1u && EndsWith(a[0], "(VUID-vkCmdDrawIndirect-drawCount-00476)"));
    std::vector<std::string> b = ValidateIndirectDraw(240u, usage, 0u, 16u, 16u, 16u, gpu);   // b: 1 problem, ending "drawCount-00488)"
    CHECK(b.size() == 1u && EndsWith(b[0], "(VUID-vkCmdDrawIndirect-drawCount-00488)"));
    std::vector<std::string> c = ValidateIndirectDraw(256u, usage, 2u, 15u, 16u, 16u, gpu);   // c: 1 problem, ending "offset-02710)"
    CHECK(c.size() == 1u && EndsWith(c[0], "(VUID-vkCmdDrawIndirect-offset-02710)"));
    std::vector<std::string> d = ValidateIndirectDraw(4096u, usage, 0u, 4u, 16u, 20u, gpu);   // d: 1 problem, ending "drawCount-00528)"
    CHECK(d.size() == 1u && EndsWith(d[0], "(VUID-vkCmdDrawIndexedIndirect-drawCount-00528)"));
}

TRACE(byhand_step8)
{
    IndirectLimits gpu{true, true, 4294967295u};
    VkBufferUsageFlags usage = VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT;
    // The words of my answer's problems (the page quotes b[0] and d[0] whole).
    CHECK(ValidateIndirectDraw(240u, usage, 0u, 16u, 16u, 16u, gpu)[0] ==
          "a buffer of 240 bytes, 256 needed (VUID-vkCmdDrawIndirect-drawCount-00488)");
    CHECK(ValidateIndirectDraw(4096u, usage, 0u, 4u, 16u, 20u, gpu)[0] ==
          "a stride of 16, which must be a multiple of 4 and at least the command's 20 bytes "
          "(VUID-vkCmdDrawIndexedIndirect-drawCount-00528)");
    // The table of further cases, each a test's.
    CHECK(ValidateIndirectDraw(16u, usage, 64u, 0u, 16u, 16u, gpu).empty());        // no draws: no size rule
    WRONG("size_no_draws", ValidateIndirectDraw(16u, usage, 64u, 0u, 16u, 16u, gpu).size() == 1u);
    CHECK(IndirectBytesNeeded(64u, 0u, 16u, 16u) == 64u);
    CHECK(ValidateIndirectDraw(4096u, usage, 0u, 1u, 12u, 16u, gpu).empty());       // one draw: no stride used
    {
        IndirectLimits one{false, true, 1u};
        std::vector<std::string> p = ValidateIndirectDraw(4096u, usage, 0u, 4u, 16u, 16u, one);
        CHECK(p.size() == 2u && EndsWith(p[0], "drawCount-02718)") && Has(p[1], "maxDrawIndirectCount") &&
              EndsWith(p[1], "drawCount-02719)"));
    }
    CHECK(ValidateIndirectDraw(4096u, usage, 0u, 4u, 20u, 20u, gpu).empty());       // 20 is the indexed command's size
    {
        std::vector<std::string> p = ValidateIndirectDraw(12u, usage, 0u, 1u, 16u, 16u, gpu);
        CHECK(p.size() == 1u && EndsWith(p[0], "(VUID-vkCmdDrawIndirect-drawCount-00487)"));
    }
    // By hand: the test that breaks five rules at once.
    {
        IndirectLimits noMulti{false, true, 4294967295u};
        CHECK(IndirectBytesNeeded(2u, 4u, 18u, 16u) == 72u);
        std::vector<std::string> p = ValidateIndirectDraw(8u, 0u, 2u, 4u, 18u, 16u, noMulti);
        CHECK(p.size() == 5u && EndsWith(p[0], "buffer-02709)") && EndsWith(p[1], "offset-02710)") &&
              EndsWith(p[2], "drawCount-02718)") && EndsWith(p[3], "drawCount-00476)") && EndsWith(p[4], "drawCount-00488)"));
        WRONG("stop_at_first", p.size() == 1u && EndsWith(p[0], "buffer-02709)"));
    }
    // By hand: "at most" in place of "smaller than": a's buffer of exactly 256 bytes reported.
    WRONG("size_strict", ValidateIndirectDraw(256u, usage, 0u, 16u, 16u, 16u, gpu)[0] ==
                             "a buffer of 256 bytes, 256 needed (VUID-vkCmdDrawIndirect-drawCount-00488)");
    // By hand: every stride compared with 20: of a to d, only a changes (b, c and d already had their one problem).
    WRONG("stride_20", ValidateIndirectDraw(240u, usage, 0u, 16u, 16u, 16u, gpu).size() == 2u);
    WRONG("stride_20", ValidateIndirectDraw(256u, usage, 2u, 15u, 16u, 16u, gpu).size() == 2u);
    WRONG("stride_20", ValidateIndirectDraw(4096u, usage, 0u, 4u, 16u, 20u, gpu).size() == 1u);
}

// ---- Step 9

TRACE(step9)
{
    std::vector<VkDrawIndirectCommand> draws = BuildSelfIdentifyingDraws(3u, 6u);   // draws: {6,1,0,0} {6,1,0,1} {6,1,0,2}
    CHECK(draws.size() == 3u);
    CHECK(draws[0].vertexCount == 6u && draws[0].instanceCount == 1u && draws[0].firstVertex == 0u && draws[0].firstInstance == 0u);
    CHECK(draws[1].vertexCount == 6u && draws[1].instanceCount == 1u && draws[1].firstVertex == 0u && draws[1].firstInstance == 1u);
    CHECK(draws[2].vertexCount == 6u && draws[2].instanceCount == 1u && draws[2].firstVertex == 0u && draws[2].firstInstance == 2u);
    IndirectLimits without{true, false, 4294967295u};                          // a device made without the feature
    std::vector<uint32_t> bad = FirstInstanceViolations(draws, without);        // bad: 1, 2
    CHECK(bad == std::vector<uint32_t>({1u, 2u}));
    IndirectLimits with{true, true, 4294967295u};                              // the course's GPU
    std::vector<uint32_t> none = FirstInstanceViolations(draws, with);          // none: empty
    CHECK(none.empty());
}

TRACE(byhand_step9)
{
    CHECK(BuildSelfIdentifyingDraws(0u, 6u).empty());
    IndirectLimits without{true, false, 4294967295u};
    std::vector<VkDrawIndirectCommand> zeros(16u, VkDrawIndirectCommand{6u, 1u, 0u, 0u});   // Step 2's case 3
    CHECK(FirstInstanceViolations(zeros, without).empty());
}
