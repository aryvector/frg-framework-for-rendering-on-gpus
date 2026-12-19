// Lesson 37's traces, each with a check for every state its comments claim (maintainer/tools/traces.py 37 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. Wrong versions: renders/variants.py, each one
// change to the lesson's answer (answer/include or answer/src). Steps 8 to 11 need no GPU. From Step 12 on, each trace
// runs an app the way main.cpp does, through RunApp, on the course's GPU (lavapipe), in a folder of the trace's own
// under the folder it runs in: Step 7's Clear app (renders/app/Source, included below), or, where the page's code sits
// inside an app's Setup or ExecuteIteration, a Probe whose Setup and ExecuteIteration run the trace's lines.
// A trace that runs apps returns at once in the build of a wrong version that does not concern it (a //~ line).
#include <Common/Colour.hpp>
#include <Common/Png.hpp>
#include <Core/Log.hpp>
#include <Core/Result.hpp>
#include <Devices/DeviceFeatureSet.hpp>
#include <Framework/App.hpp>
#include <Framework/Run.hpp>
#include <Framework/Steps.hpp>
#include <Presentation/FrameRing.hpp>
#include <Resources/Image.hpp>
#include "app/Source/Clear.cpp"
#include "trace_support.hpp"

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <functional>
#include <initializer_list>
#include <memory>
#include <regex>
#include <sstream>
#include <string>
#include <vector>

using namespace FRG;
using namespace FRG::Core;
using namespace FRG::Devices;
using namespace FRG::Framework;
using namespace FRG::Presentation;

namespace
{
// stdout unbuffered: a wrong version that crashes still shows the checks it failed before it did
const int unbuffered = std::setvbuf(stdout, nullptr, _IONBF, 0);

// ---- the log, kept in memory while a trace that needs no app runs
struct Listen final
{
    std::shared_ptr<MemorySink> sink = std::make_shared<MemorySink>();
    Listen() { Log::Reset(); Log::AddSink(sink); }
    ~Listen() { Log::Reset(); }
    std::vector<std::string> Lines(std::string_view category) const
    {
        std::vector<std::string> out;
        for (const LogRecord& r : sink->Records()) if (r.category == category) out.push_back(r.message);
        return out;
    }
};

bool Has(const std::string& text, const std::string& part) { return text.find(part) != std::string::npos; }
size_t Count(const std::string& text, const std::string& part)
{
    size_t n = 0;
    for (size_t at = text.find(part); at != std::string::npos; at = text.find(part, at + 1)) ++n;
    return n;
}
// True in the build of a wrong version that is not one of @p mine: the trace has nothing to show there.
bool Others(std::initializer_list<const char*> mine)
{
    const std::string v = trace::Variant();
    if (v.empty()) return false;
    for (const char* m : mine) if (v == m) return false;
    return true;
}
// A folder of the trace's own, emptied: the app's folder, as RunApps gives an app its Apps/NNx.
std::filesystem::path Fresh(const std::string& name)
{
    const std::filesystem::path f = std::filesystem::current_path() / ("run-" + name);
    std::filesystem::remove_all(f);
    std::filesystem::create_directories(f);
    return f;
}
std::string Read(const std::filesystem::path& file)
{
    std::ifstream in(file);
    std::stringstream s; s << in.rdbuf();
    return s.str();
}
std::string Log37(const std::filesystem::path& folder, const char* name = "Clear") { return Read(folder / "Output" / (std::string(name) + ".log")); }
std::string Summary(const std::filesystem::path& folder, const char* name = "Clear") { return Read(folder / "Output" / (std::string(name) + ".run.txt")); }

// What main.cpp's Run<Apps::Clear> hands RunApp: a function that makes the app.
const std::function<std::unique_ptr<App>()> make = [] { return std::unique_ptr<App>(std::make_unique<Apps::Clear>()); };

// ---- a Probe: an app whose Setup and ExecuteIteration are a trace's lines; the protected members it uses made public
class Probe final : public App
{
public:
    Probe() : App("Probe", "A trace of Lesson 37's framework") {}
    using App::CreateDevice;
    using App::SetFramesInFlight;
    using App::TargetFormat;
    using App::TargetExtent;
    using App::TargetViewport;
    using App::TargetScissor;
    using App::TargetImages;
    using App::ShaderPath;
    using App::OutputFolder;
    std::function<Result<void>(Probe&)> setup;
    std::function<Result<void>(Probe&, Frame&)> frame;
    uint32_t inFlight{1u};
    Result<void> Setup() override
    {
        if (setup) return setup(*this);
        if (inFlight != 1u) SetFramesInFlight(inFlight);
        return CreateDevice(DeviceFeatureSet{});
    }
    Result<void> ExecuteIteration(Frame& f) override { return frame ? frame(*this, f) : Submit(f, Record(f)); }
    // Clear's frame: the target cleared to plum, left in its final layout; the command buffer, ended.
    static VkCommandBuffer Record(Frame& frame)
    {
        const VkCommandBuffer cb = frame.CommandBuffer();
        VkCommandBufferBeginInfo begin{};
        begin.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
        vkBeginCommandBuffer(cb, &begin);
        const VkImage image = frame.Target().Image();
        Resources::TransitionImage(cb, image, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
        const VkClearColorValue clear = Common::Colours::Plum.AsClearColor();
        const VkImageSubresourceRange all{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
        vkCmdClearColorImage(cb, image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &clear, 1u, &all);
        Resources::TransitionImage(cb, image, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, frame.Target().FinalLayout());
        vkEndCommandBuffer(cb);
        return cb;
    }
    static Result<void> Submit(Frame& frame, VkCommandBuffer cb) { return frame.Submit(cb); }
};
// Runs a Probe in @p folder with @p args; @p prepare sets its hooks.
int RunProbe(const std::filesystem::path& folder, std::vector<const char*> args, const std::function<void(Probe&)>& prepare)
{
    args.insert(args.begin(), "Probe");
    return RunApp([&] { auto p = std::make_unique<Probe>(); prepare(*p); return std::unique_ptr<App>(std::move(p)); },
                  static_cast<int>(args.size()), args.data(), folder);
}
// Step 19's app: Clear's frames, three in flight.
const std::function<std::unique_ptr<App>()> make3 = [] { auto p = std::make_unique<Probe>(); p->inFlight = 3u; return std::unique_ptr<App>(std::move(p)); };
} // namespace

// ================================================================ Step 8: the slot
TRACE(step8_slot)
{
    FrameRing ring{2u};                            // two slots
    uint32_t a = ring.SlotFor(0u);                 // a: 0
    CHECK(a == 0u);
    uint32_t b = ring.SlotFor(1u);                 // b: 1
    CHECK(b == 1u);
    uint32_t c = ring.SlotFor(2u);                 // c: 0: frame 2 takes the slot frame 0 had
    CHECK(c == 0u);
    WRONG("slot_two", c == 0u);
    WRONG("slot_off_by_one", a == 1u && b == 0u && c == 1u);
    FrameRing three{3u};                           // three slots
    uint32_t d = three.SlotFor(5000000002u);       // d: 1, the remainder of 5,000,000,002 by 3
    CHECK(d == 1u);
    WRONG("slot_cast_first", d == 0u);
    WRONG("slot_two", d == 0u);
}

TRACE(byhand_step8)
{
    FrameRing three{3u};
    CHECK(three.SlotFor(0u) == 0u && three.SlotFor(2u) == 2u && three.SlotFor(3u) == 0u && three.SlotFor(7u) == 1u);
    WRONG("slot_two", three.SlotFor(2u) == 0u && three.SlotFor(7u) == 1u);
    FrameRing one{1u};
    CHECK(one.SlotFor(0u) == 0u && one.SlotFor(41u) == 0u);
    CHECK(static_cast<uint32_t>(5000000002u) == 705032706u && 705032706u % 3u == 0u);   // the cast first: frame 705,032,706
}

// ================================================================ Step 9: what to wait for
TRACE(step9_wait)
{
    FrameRing ring{2u};                            // two slots
    bool first = ring.IsFirstUseOfSlot(1u);        // first: true: frames 0 and 1 each open a slot
    CHECK(first);
    bool has = false;
    uint64_t w = ring.FrameToWaitFor(4u, has);     // w: 2, has: true: frame 2 last used slot 0
    CHECK(w == 2u && has);
    w = ring.FrameToWaitFor(1u, has);              // w: 0, has: false: nothing to wait for; the 0 names no frame
    CHECK(w == 0u && !has);
    WRONG("wait_always_subtract", w == 18446744073709551615u && !has);
    WRONG("has_only_set_true", w == 18446744073709551615u && has);
}

TRACE(byhand_step9)
{
    bool has = false;
    FrameRing one{1u};
    CHECK(one.FrameToWaitFor(5u, has) == 4u && has);
    CHECK(one.FrameToWaitFor(1u, has) == 0u && has);
    CHECK(!one.IsFirstUseOfSlot(1u) && one.IsFirstUseOfSlot(0u));
    FrameRing three{3u};
    CHECK(three.IsFirstUseOfSlot(2u) && !three.IsFirstUseOfSlot(3u));
    WRONG("first_at_or_below", three.IsFirstUseOfSlot(3u) && one.IsFirstUseOfSlot(1u));
    CHECK(three.FrameToWaitFor(5000000002u, has) == 4999999999u && has);
    FrameRing two{2u};
    CHECK(!two.IsFirstUseOfSlot(2u));
}

// ================================================================ Step 10: the waits, recorded
TRACE(step10_waits)
{
    FrameRing ring{2u};
    uint64_t mean = ring.MeanWaitNs();             // mean: 0: no samples, so no division
    CHECK(mean == 0u && ring.WorstWaitNs() == 0u && ring.WaitSamples() == 0u);
    ring.RecordWait(1000u);
    ring.RecordWait(200000u);
    ring.RecordWait(3000u);                        // samples: 3, total: 204000, worst: 200000
    CHECK(ring.WaitSamples() == 3u && ring.WorstWaitNs() == 200000u);
    WRONG("worst_last", ring.WorstWaitNs() == 3000u);
    mean = ring.MeanWaitNs();                      // mean: 68000
    CHECK(mean == 68000u);
    WRONG("mean_is_total", mean == 204000u);
}

TRACE(byhand_step10)
{
    FrameRing ring{2u};
    ring.RecordWait(1000u);
    ring.RecordWait(3000u);
    ring.RecordWait(200000u);                      // the test's order: the longest last
    CHECK(ring.WorstWaitNs() == 200000u);
    WRONG("worst_last", ring.WorstWaitNs() == 200000u);
}

// ================================================================ Step 11: RunSteps
TRACE(step11_steps)
{
    Listen listen; //~
    Step ok{"device", [] { return Ok(); }};
    Step no{"geometry", [] { return Result<void>{Error{ErrorCode::NotSupported, "no mesh"}}; }};
    Result<void> r = RunSteps("Setup", {ok, no, ok});   // r: NotSupported, one frame added, "Setup: geometry"
    CHECK(!r.HasValue() && r.GetError().Code() == ErrorCode::NotSupported);
    CHECK(r.GetError().Frames().size() == 1u && r.GetError().Frames()[0].what == "Setup: geometry");
    WRONG("no_context", !r.HasValue() && r.GetError().Frames().empty());
    const std::vector<std::string> lines = listen.Lines("Steps"); //~
    CHECK(lines.size() == 2u);                     // the third step never ran: it would have logged a line
    CHECK(!lines.empty() && std::regex_match(lines[0], std::regex(R"(Setup: step 1 of 3, device: \d+\.\d ms)")));
    WRONG("two_decimals", !lines.empty() && std::regex_match(lines[0], std::regex(R"(Setup: step 1 of 3, device: \d+\.\d\d ms)")));
    CHECK(lines[1].rfind("Setup failed at step 2 of 3, geometry: NotSupported: no mesh", 0) == 0u);
    Result<void> outer = RunSteps("Load", {{"setup", [&] { return RunSteps("Setup", {ok, no}); }}});
                                                   // one line for r's failure, one for outer's: logged once each
    CHECK(!outer.HasValue() && outer.GetError().Frames().size() == 2u);
    CHECK(outer.GetError().Frames().size() == 2u && outer.GetError().Frames()[0].what == "Setup: geometry" && outer.GetError().Frames()[1].what == "Load: setup");
    size_t failed = 0; //~
    for (const std::string& l : listen.Lines("Steps")) failed += Has(l, "failed at") ? 1u : 0u; //~
    CHECK(failed == 2u);
    WRONG("log_every_level", failed == 3u);
    WRONG("flag_never_cleared", failed == 1u);
}

TRACE(byhand_step11)
{
    Listen listen;
    CHECK(RunSteps("Empty", {}).HasValue());
    CHECK(listen.Lines("Steps").empty());
    const Result<void> empty = RunSteps("Setup", {Step{"nothing", {}}});
    CHECK(!empty.HasValue() && empty.GetError().Code() == ErrorCode::InvalidArgument && empty.GetError().Detail() == "the step has nothing to run");
}

// ================================================================ Step 12: the frame
TRACE(step12_submit)
{
    if (Others({"submit_unguarded"})) return; //~
    const std::filesystem::path folder = Fresh("step12"); //~
    Result<void> firstResult = Ok(), secondResult = Ok(); //~
    const int code = RunProbe(folder, {"--frames", "1"}, [&](Probe& p) { p.frame = [&](Probe&, Frame& frame) -> Result<void> { //~
    VkCommandBuffer cb = Probe::Record(frame); //~
    Result<void> first = frame.Submit(cb);         // first: ok
    Result<void> second = frame.Submit(cb);        // second: InvalidArgument, "Frame::Submit called twice in frame 0:
                                                   // a frame submits once"; nothing reached the queue
    firstResult = first; secondResult = second; //~
    return first; //~
    }; }); //~
    CHECK(firstResult.HasValue());
    CHECK(!secondResult.HasValue() && secondResult.GetError().Code() == ErrorCode::InvalidArgument);
    CHECK(secondResult.GetError().Detail() == "Frame::Submit called twice in frame 0: a frame submits once");
    CHECK(code == 0);
    WRONG("submit_unguarded", code == 1 && !secondResult.HasValue() && secondResult.GetError().Code() == ErrorCode::ValidationFailed);
}

// ================================================================ Step 13: the app's state, and what it lends
TRACE(step13_accessors)
{
    if (Others({"output_folder_fixed", "viewport_turned", "shader_beside_source"})) return; //~
    const std::filesystem::path folder = Fresh("step13"); //~
    VkFormat f{}; VkViewport v{}; std::filesystem::path s, o; //~
    const int code = RunProbe(folder, {"--width", "24", "--height", "16"}, [&](Probe& p) { p.setup = [&](Probe& app) -> Result<void> { //~
    Result<void> made = app.CreateDevice(DeviceFeatureSet{});          // made: ok
    VkFormat format = app.TargetFormat();                               // format: VK_FORMAT_R8G8B8A8_UNORM
    VkViewport viewport = app.TargetViewport();                         // viewport: 0, 0, 24 x 16, depths 0 to 1
    std::filesystem::path shader = app.ShaderPath("Shaders/x.vert");    // shader: <folder>/Source/Shaders/x.vert
    std::filesystem::path out = app.OutputFolder();                     // out: <folder>/Output
    f = format; v = viewport; s = shader; o = out; //~
    return made; //~
    }; }); //~
    CHECK(code == 0 && f == VK_FORMAT_R8G8B8A8_UNORM);
    CHECK(v.x == 0.f && v.y == 0.f && v.width == 24.f && v.height == 16.f && v.minDepth == 0.f && v.maxDepth == 1.f);
    WRONG("viewport_turned", v.width == 16.f && v.height == 24.f);
    CHECK(s == folder / "Source" / "Shaders/x.vert");
    WRONG("shader_beside_source", s == folder / "Shaders/x.vert");
    CHECK(o == folder / "Output");
    CHECK(std::filesystem::exists(folder / "Output" / "Probe.log"));
}

TRACE(byhand_step13)
{
    if (Others({"output_folder_fixed"})) return;
    const std::filesystem::path folder = Fresh("step13b");
    const std::filesystem::path elsewhere = folder / "elsewhere";
    const std::string arg = elsewhere.generic_string();
    const char* argv[] = {"Clear", "--output_folder", arg.c_str()};
    const int code = RunApp(make, 3, argv, folder);
    CHECK(code == 0 && std::filesystem::exists(elsewhere / "Clear.log") && !std::filesystem::exists(folder / "Output"));
    WRONG("output_folder_fixed", code == 0 && !std::filesystem::exists(elsewhere / "Clear.log") && std::filesystem::exists(folder / "Output" / "Clear.log"));
}

// ================================================================ Step 14: the instance and the surface
TRACE(step14_instance)
{
    if (Others({"validation_always_off"})) return; //~
    const std::filesystem::path folder = Fresh("step14"); //~
    const char* window[] = {"Clear", "--window"};
    int a = RunApp(make, 2, window, folder);       // a: 1: "this build has no window support: ..."
    CHECK(a == 1);
    CHECK(Has(Log37(folder), "this build has no window support: it was built without GLFW (RunApps.bat NNx window, or RunProject.bat NAME window, builds one with it)"));
    const char* wrong[] = {"Clear", "--wrong_layout"};
    int b = RunApp(make, 2, wrong, folder);        // b: 1: the layer reports the target left in GENERAL
    CHECK(b == 1 && Has(Log37(folder), "current layout is VK_IMAGE_LAYOUT_GENERAL"));
    WRONG("validation_always_off", b == 0);
    const char* off[] = {"Clear", "--wrong_layout", "--validation", "false"};
    int c = RunApp(make, 4, off, folder);          // c: 0: no layer, so nobody reports it
    CHECK(c == 0);
}

TRACE(byhand_step14)
{
    if (Others({})) return;
    const std::filesystem::path folder = Fresh("step14b");
    const char* headless[] = {"Clear", "--headless_surface"};
    const int code = RunApp(make, 2, headless, folder);
    CHECK(code == 1);
    CHECK(Has(Log37(folder), "VK_EXT_headless_surface"));
}

// ================================================================ Step 15: choosing the GPU, and the device
TRACE(step15_gpu)
{
    if (Others({"gpu_case_kept", "addresses_always"})) return; //~
    const std::filesystem::path folder = Fresh("step15"); //~
    const char* upper[] = {"Clear", "--gpu", "LLVMPIPE"};
    int a = RunApp(make, 3, upper, folder);        // a: 0: "llvmpipe (LLVM 21.1.7, 256 bits)" holds it, case ignored
    CHECK(a == 0);
    WRONG("gpu_case_kept", a == 1);
    WRONG("addresses_always", a == 1 && Has(Log37(folder), "VUID-VkMemoryAllocateInfo-flags-03331"));
    const char* none[] = {"Clear", "--gpu", "nvidia"};
    int b = RunApp(make, 3, none, folder);         // b: 1, and the log says "no GPU matches --gpu nvidia;
                                                   // the GPUs: 0: llvmpipe (LLVM 21.1.7, 256 bits)"
    CHECK(b == 1);
    CHECK(Has(Log37(folder), "no GPU matches --gpu nvidia; the GPUs: 0: llvmpipe (LLVM 21.1.7, 256 bits)"));
}

TRACE(byhand_step15)
{
    if (Others({"gpu_index_as_name"})) return;
    const std::filesystem::path folder = Fresh("step15b");
    const char* index[] = {"Clear", "--gpu", "0"};
    const int code = RunApp(make, 3, index, folder);
    CHECK(code == 0);
    WRONG("gpu_index_as_name", code == 1 && Has(Log37(folder), "no GPU matches --gpu 0; the GPUs: 0: llvmpipe (LLVM 21.1.7, 256 bits)"));
}

// ================================================================ Step 16: frame resources, targets, CreateDevice
TRACE(step16_create)
{
    if (Others({"pool_no_reset", "capture_small"})) return; //~
    const std::filesystem::path folder = Fresh("step16"); //~
    size_t t = 0; Result<void> secondResult = Ok(); //~
    const int code = RunProbe(folder, {"--frames", "2"}, [&](Probe& p) { p.setup = [&](Probe& app) -> Result<void> { //~
    app.SetFramesInFlight(3u);
    Result<void> made = app.CreateDevice(DeviceFeatureSet{});    // made: ok, after six steps
    size_t targets = app.TargetImages().size();                  // targets: 3, an image for each slot
    Result<void> again = app.CreateDevice(DeviceFeatureSet{});   // again: InvalidArgument,
                                                                 // "CreateDevice called twice: an app has one device"
    t = targets; secondResult = again; //~
    return made; //~
    }; }); //~
    CHECK(t == 3u);
    CHECK(!secondResult.HasValue() && secondResult.GetError().Code() == ErrorCode::InvalidArgument);
    CHECK(secondResult.GetError().Detail() == "CreateDevice called twice: an app has one device");
    const std::string log = Log37(folder, "Probe"); //~
    CHECK(Has(log, "CreateDevice: step 6 of 6, targets: ") && Has(log, "Probe runs on llvmpipe (LLVM 21.1.7, 256 bits), target 512 x 512, offscreen"));
    CHECK(code == 0);
    WRONG("pool_no_reset", code == 1 && Has(log, "VUID-vkResetCommandBuffer-commandBuffer-00046") && Has(log, "The validation layer reported"));
    WRONG("capture_small", code == 1 && Has(log, "VUID-vkCmdCopyImageToBuffer-pRegions-00183"));
}

TRACE(byhand_step16)
{
    if (Others({})) return;
    const std::filesystem::path folder = Fresh("step16b");
    VkImageUsageFlags usage = 0u;
    const int code = RunProbe(folder, {}, [&](Probe& p) { p.setup = [&](Probe& app) -> Result<void> {
        Result<void> made = app.CreateDevice(DeviceFeatureSet{});
        if (made) usage = app.TargetImages()[0].Usage();
        return made;
    }; });
    const VkImageUsageFlags promised = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_SAMPLED_BIT |
                                       VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
    CHECK(code == 0 && usage == promised);
}

// ================================================================ Step 17: the command line
TRACE(step17_options)
{
    if (Others({})) return; //~
    const std::filesystem::path folder = Fresh("step17"); //~
    const char* purple[] = {"Clear", "--colour", "purple"};
    int a = RunApp(make, 3, purple, folder);       // a: 2: the parser refused it; no Output folder was made
    CHECK(a == 2 && !std::filesystem::exists(folder / "Output"));
    const char* narrow[] = {"Clear", "--width", "0"};
    int b = RunApp(make, 3, narrow, folder);       // b: 2: "--width and --height must be at least 1"
    // the message goes to the console only, before any log file is open: app.out 102-105 shows it //~
    CHECK(b == 2 && !std::filesystem::exists(folder / "Output"));
}

// ================================================================ Step 18: the output folder, and the log file
TRACE(step18_output)
{
    if (Others({"log_appended"})) return; //~
    const std::filesystem::path folder = Fresh("step18"); //~
    const char* three[] = {"Clear", "--frames", "3"};
    int a = RunApp(make, 3, three, folder);        // a: 0: <folder>/Output made, Clear.log written
    int b = RunApp(make, 3, three, folder);        // b: 0: Clear.log replaced: one "Finished" line, the second run's
    CHECK(a == 0 && b == 0);
    CHECK(Count(Log37(folder), "Finished: ok, exit code 0") == 1u);
    WRONG("log_appended", Count(Log37(folder), "Finished: ok, exit code 0") == 2u);
}

// ================================================================ Step 19: the frames
TRACE(step19_frames)
{
    if (Others({"no_wait", "no_fence_reset", "capture_unwaited"})) return; //~
    const std::filesystem::path folder = Fresh("step19"); //~
    const char* seven[] = {"Clear", "--frames", "7"};
    int code = RunApp(make3, 3, seven, folder);    // code: 0; the summary: "frames in flight: 3, waits: 4",
                                                   // "frames run: 7"
    const std::string summary = Summary(folder, "Probe"); //~
    CHECK(code == 0 && Has(summary, "frames in flight: 3, waits: 4") && Has(summary, "frames run: 7"));
    CHECK(Has(Log37(folder, "Probe"), "3 frames in flight: the CPU waited for a slot 4 times, ") && Has(Log37(folder, "Probe"), " us on average, ") && Has(Log37(folder, "Probe"), " us at worst"));
    WRONG("no_wait", code == 1 && Has(Log37(folder, "Probe"), "VUID-vkResetFences-pFences-01123"));
    WRONG("no_fence_reset", code == 1 && Has(Log37(folder, "Probe"), "VUID-vkQueueSubmit2-fence-04894"));
    WRONG("capture_unwaited", code == 0 && Has(summary, "validation errors: 0"));
}

// ================================================================ Step 20: the capture
TRACE(step20_capture)
{
    if (Others({"no_invalidate", "swap_always"})) return; //~
    const std::filesystem::path folder = Fresh("step20"); //~
    const char* sized[] = {"Clear", "--width", "8", "--height", "4"};
    int code = RunApp(make, 5, sized, folder);     // code: 0; Output/Clear_frame0000.png: 8 x 4,
                                                   // every texel plum, (102, 0, 51, 255)
    Common::Picture png; //~
    const bool read = Common::ReadPng(folder / "Output" / "Clear_frame0000.png", png); //~
    bool plum = read && png.width == 8u && png.height == 4u; //~
    for (size_t i = 0; plum && i < png.rgba.size(); i += 4u) plum = png.rgba[i] == 102u && png.rgba[i + 1u] == 0u && png.rgba[i + 2u] == 51u && png.rgba[i + 3u] == 255u; //~
    CHECK(code == 0 && plum);
    WRONG("no_invalidate", code == 0 && plum);
    WRONG("swap_always", code == 0 && read && png.rgba[0] == 51u && png.rgba[2] == 102u);
}

// ================================================================ Step 21: a whole run
TRACE(step21_run)
{
    if (Others({"no_count"})) return; //~
    const std::filesystem::path folder = Fresh("step21"); //~
    const char* fail[] = {"Clear", "--fail_at", "2"};
    int a = RunApp(make, 3, fail, folder);         // a: 1; the summary: "setup: FAILED", "frames run: 0"
    CHECK(a == 1 && Has(Summary(folder), "setup: FAILED") && Has(Summary(folder), "frames run: 0"));
    const char* wrong[] = {"Clear", "--wrong_layout"};
    int b = RunApp(make, 2, wrong, folder);        // b: 1; the summary: "validation errors: 1"
    CHECK(b == 1 && Has(Summary(folder), "validation errors: 1"));
    CHECK(!std::filesystem::exists(folder / "Output" / "Clear_frame0000.png"));   // the capture failed: no picture
    WRONG("no_count", b == 1);
}

TRACE(byhand_step19)
{
    if (Others({})) return;
    const std::filesystem::path folder = Fresh("step19b");
    const char* past[] = {"Clear", "--frames", "3", "--capture_frame", "5"};
    const int a = RunApp(make, 5, past, folder);
    CHECK(a == 0 && Has(Log37(folder), "--capture_frame 5 is past the last frame: nothing is captured"));
    size_t pictures = 0u;
    std::error_code none;                          // no Output folder: no pictures, rather than an exception
    for (const auto& e : std::filesystem::directory_iterator(folder / "Output", none)) pictures += e.path().extension() == ".png" ? 1u : 0u;
    CHECK(pictures == 0u && !Has(Summary(folder), "capture: "));
    const char* one[] = {"Clear", "--frames", "3"};
    const int b = RunApp(make, 3, one, folder);
    CHECK(b == 0 && !Has(Summary(folder), "frames in flight") && Has(Summary(folder), "frames run: 3"));
    const int c = RunProbe(folder, {}, [](Probe& p) { p.frame = [](Probe&, Frame&) -> Result<void> { return Ok(); }; });
    CHECK(c == 1 && Has(Log37(folder, "Probe"), "ExecuteIteration must Submit exactly once; frame 0 submitted 0 times"));
}
