/**
 * @file    Test37Framework.cpp
 * @brief   Lesson 37. The framework: steps, the command line, the frame loop, the log file, the captures, the summary.
 * @details Each run test makes a small app here and runs it with RunApp, as main.cpp's Run does, into a folder of its
 *          own under the system's temporary folder; then reads what the run left there.
 */
#include "TestSupport.hpp"
#include "GpuSupport.hpp"
#include "GpuDevice.hpp"
#include <Common/Colour.hpp>
#include <Common/Png.hpp>
#include <Core/Log.hpp>
#include <Core/Result.hpp>
#include <Framework/App.hpp>
#include <Framework/Capture.hpp>
#include <Framework/Run.hpp>
#include <Framework/Steps.hpp>
#include <GpuMemory/MemoryAllocator.hpp>
#include <Resources/Buffer.hpp>
#include <Resources/DepthTarget.hpp>
#include <Resources/Image.hpp>

#include <algorithm>
#include <cstring>

#include <filesystem>
#include <fstream>
#include <functional>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

using namespace FRG::Core;
using namespace FRG::Framework;

namespace
{
/// Every line logged while it lives, kept off the console.
struct Listen final
{
    std::shared_ptr<MemorySink> sink = std::make_shared<MemorySink>();
    Listen() { Log::Reset(); Log::AddSink(sink); }
    ~Listen() { Log::Reset(); }
    [[nodiscard]] std::vector<std::string> Lines(std::string_view category) const
    {
        std::vector<std::string> out;
        for (const LogRecord& r : sink->Records()) if (r.category == category) out.push_back(r.message);
        return out;
    }
};

/// A small app whose every part a test can change.
class Probe : public App
{
public:
    Probe() : App("Probe", "A test of the framework")
    {
        AddOption("count", "a whole number", count);
        AddOption("scale", "a float", scale);
        AddOption("loud", "a flag", loud);
        AddOption("label", "some text", label);
        AddOption("where", "a path", where);
        AddChoiceOption("colour", "a colour", ChoiceTable<FRG::Common::Colour>{{"red", FRG::Common::Colours::Red}, {"green", FRG::Common::Colours::Green},
                                                                               {"blue", FRG::Common::Colours::Blue}}, colour, "red");
    }
    /// Logs from a member function, as an app does: its LogCategory() is App's.
    void Say() const { LogInfo() << LogCategory() << "hello from a member function" << End(); }
    Result<void> Setup() override
    {
        seenInSetup = {count, scale, loud, label, where.generic_string()};
        if (setupFails) return Failed(ErrorCode::NotSupported, "this test asked Setup to fail");
        if (skipDevice) return Ok();
        if (inFlight != 1u) SetFramesInFlight(inFlight);
        auto made = CreateDevice(FRG::Devices::DeviceFeatureSet{});
        if (made && readAccessors)
        {
            reached.instance = Instance().Handle() != VK_NULL_HANDLE;
            reached.device = Device().Handle() != VK_NULL_HANDLE;
            reached.pool = SetupPool().Handle() != VK_NULL_HANDLE;
            reached.allocations = Allocator().Stats().liveAllocations;
            reached.graphics = Features().NeedsGraphics();
            reached.functions = Functions().LoadedCount();
            reached.targets = TargetImages().size();
            for (const TargetImage& t : TargetImages()) reached.images.push_back(t.Image());
            reached.format = TargetFormat();
            reached.usage = TargetImages().front().Usage();
            reached.extent = TargetExtent();
            reached.width = TargetWidth();
            reached.height = TargetHeight();
            reached.viewport = TargetViewport();
            reached.scissor = TargetScissor();
            reached.shader = ShaderPath("Shaders/x.vert").generic_string();
            reached.output = OutputFolder().generic_string();
        }
        return made;
    }
    Result<void> ExecuteIteration(Frame& frame) override
    {
        ++iterations;
        slots.push_back(frame.Slot());
        targetIndices.push_back(frame.Target().Index());
        slotCount = frame.SlotCount();
        const VkCommandBuffer cb = frame.CommandBuffer();
        VkCommandBufferBeginInfo begin{};
        begin.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
        vkBeginCommandBuffer(cb, &begin);
        const VkImage image = frame.Target().Image();
        FRG::Resources::TransitionImage(cb, image, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
        // Frame 0 is drawn in the chosen colour, every later frame in that colour's channels turned round once more.
        FRG::Common::Colour c = colour;
        for (uint64_t i = 0; i < frame.Index(); ++i) c = {c.b, c.r, c.g, 1.f};
        const VkClearColorValue clear = c.AsClearColor();
        const VkImageSubresourceRange all{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
        vkCmdClearColorImage(cb, image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &clear, 1u, &all);
        const VkImageLayout last = wrongLayout ? VK_IMAGE_LAYOUT_GENERAL : frame.Target().FinalLayout();
        FRG::Resources::TransitionImage(cb, image, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, last);
        vkEndCommandBuffer(cb);
        if (submissions == 0) return Ok();
        auto first = frame.Submit(cb);
        if (submissions == 2) secondSubmit = frame.Submit(cb).HasValue() ? 1 : -1;
        return first;
    }
    Result<void> Cleanup() override { cleaned = true; return Ok(); }

    uint32_t count{3u};
    float scale{0.5f};
    bool loud{false};
    std::string label{"none"};
    std::filesystem::path where{"here"};
    FRG::Common::Colour colour{};
    std::vector<std::string> unused;
    struct Seen { uint32_t count; float scale; bool loud; std::string label; std::string where; } seenInSetup{};
    struct Reached
    {
        bool instance{false}, device{false}, pool{false}, graphics{false};
        uint64_t allocations{0u};
        size_t functions{0u}, targets{0u};
        VkFormat format{VK_FORMAT_UNDEFINED};
        VkImageUsageFlags usage{0u};
        VkExtent2D extent{};
        uint32_t width{0u}, height{0u};
        VkViewport viewport{};
        VkRect2D scissor{};
        std::string shader, output;
        std::vector<VkImage> images;   // each target's image, in TargetImages' order
    } reached{};
    bool setupFails{false}, skipDevice{false}, wrongLayout{false}, readAccessors{false};
    int submissions{1}, secondSubmit{0}, iterations{0};
    uint32_t inFlight{1u}, slotCount{0u};
    std::vector<uint32_t> slots, targetIndices;   // each frame's Slot() and Target().Index(), in order
    bool cleaned{false};
};

/// Runs a Probe the test can set up and look at afterwards; the folder is the test's own, emptied first.
struct ProbeRun final
{
    std::filesystem::path folder;
    std::function<void(Probe&)> prepare;
    // What the app was, read just before it was destroyed (Cleanup runs before it).
    int iterations{-1}, secondSubmit{0};
    bool cleaned{false};
    uint32_t slotCount{0u};
    std::vector<uint32_t> slots, targetIndices;
    Probe::Seen seen{};
    Probe::Reached reached{};
    explicit ProbeRun(std::string name) : folder{std::filesystem::temp_directory_path() / ("frg-test37-" + name)}
    {
        std::filesystem::remove_all(folder);
    }
    int Run(std::vector<std::string> args)
    {
        args.insert(args.begin(), "probe");
        std::vector<const char*> argv;
        for (const auto& a : args) argv.push_back(a.c_str());
        return RunApp([this] {
            auto app = std::make_unique<Watched>(*this);
            if (prepare) prepare(*app);
            return std::unique_ptr<App>(std::move(app));
        }, static_cast<int>(argv.size()), argv.data(), folder);
    }
    [[nodiscard]] std::string Read(const std::string& file) const
    {
        std::ifstream in(folder / "Output" / file);
        std::stringstream s; s << in.rdbuf();
        return s.str();
    }
private:
    struct Watched final : Probe
    {
        ProbeRun& run;
        explicit Watched(ProbeRun& r) : run{r} {}
        ~Watched() override { run.iterations = iterations; run.secondSubmit = secondSubmit; run.cleaned = cleaned; run.seen = seenInSetup;
                              run.reached = reached; run.slots = slots; run.targetIndices = targetIndices; run.slotCount = slotCount; }
    };
};

/// An app that keeps one number per slot. Each frame writes its frame number into its slot's buffer from the CPU, and its
/// commands copy that buffer into the frame's own place in `seen`. With `shared`, every frame uses slot 0's buffer: the
/// mistake Lesson 37, Step 2 measured.
class Stamp : public App
{
public:
    Stamp() : App("Stamp", "One number per slot") {}
    Result<void> Setup() override
    {
        SetFramesInFlight(inFlight);
        if (auto made = CreateDevice(FRG::Devices::DeviceFeatureSet{}); !made) return made;
        for (uint32_t slot = 0u; slot < FramesInFlight(); ++slot)
        {
            auto made = FRG::Resources::BufferBuilder().SetSize(4u).AddUsage(VK_BUFFER_USAGE_TRANSFER_SRC_BIT)
                            .SetMemory(FRG::GpuMemory::MemoryUsage::HostVisible).SetDebugName("stamp")
                            .Build(Device(), Allocator());
            if (!made) return made.GetError();
            stamps.push_back(std::move(made).Value());
        }
        auto made = FRG::Resources::BufferBuilder().SetSize(4u * Standard().frames).AddUsage(VK_BUFFER_USAGE_TRANSFER_DST_BIT)
                        .SetMemory(FRG::GpuMemory::MemoryUsage::HostCached).SetDebugName("seen").Build(Device(), Allocator());
        if (!made) return made.GetError();
        seen.emplace(std::move(made).Value());
        return Ok();
    }
    Result<void> ExecuteIteration(Frame& frame) override
    {
        // The slot's buffer is free: the framework waited for the frame that used this slot last.
        FRG::Resources::Buffer& stamp = stamps[shared ? 0u : frame.Slot()];
        const uint32_t number = static_cast<uint32_t>(frame.Index());
        std::memcpy(stamp.MappedData(), &number, sizeof number);
        if (auto flushed = stamp.Flush(); !flushed) return flushed;
        const VkCommandBuffer cb = frame.CommandBuffer();
        VkCommandBufferBeginInfo begin{};
        begin.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
        vkBeginCommandBuffer(cb, &begin);
        const VkBufferCopy into{0u, 4u * frame.Index(), 4u};
        vkCmdCopyBuffer(cb, stamp.Handle(), seen->Handle(), 1u, &into);
        FRG::Resources::RecordHostReadBarrier(cb, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);   // Cleanup reads it
        FRG::Resources::TransitionImage(cb, frame.Target().Image(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                                        frame.Target().FinalLayout());
        vkEndCommandBuffer(cb);
        return frame.Submit(cb);
    }
    /// After the frames, with the device idle: every frame's copy has landed.
    Result<void> Cleanup() override
    {
        if (!seen) return Ok();
        if (auto fresh = seen->Invalidate(); !fresh) return fresh;
        read.resize(Standard().frames);
        std::memcpy(read.data(), seen->MappedData(), 4u * read.size());
        return Ok();
    }
    uint32_t inFlight{2u};
    bool shared{false};
    std::vector<FRG::Resources::Buffer> stamps;
    std::optional<FRG::Resources::Buffer> seen;
    std::vector<uint32_t> read;   // read[f]: the number frame f's commands copied
};

/// An app that asks for two images of its own beside the target: a depth target cleared to `depth`, and a half-float
/// colour image cleared to frame N's colour (N / 4, 0.5, 2, 1), whose red says which frame it is. It asks every frame.
class Snap : public App
{
public:
    Snap() : App("Snap", "Captures of its own images") {}
    Result<void> Setup() override
    {
        if (auto made = CreateDevice(FRG::Devices::DeviceFeatureSet{}); !made) return made;
        const VkImageUsageFlags copies = VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
        auto target = FRG::Resources::MakeDepthTarget(Device(), Allocator(), SetupPool(), {8u, 4u}, VK_SAMPLE_COUNT_1_BIT, copies);
        if (!target) return target.GetError();
        depthTarget.emplace(std::move(target).Value());
        if (auto made = FRG::Resources::ImageBuilder().SetExtent(8u, 4u).SetFormat(colourFormat).AddUsage(copies | VK_IMAGE_USAGE_SAMPLED_BIT)
                            .SetDebugName("hdr").Build(Device(), Allocator()).MoveInto(colour); !made)
            return made;
        if (extraKind == "msaa")   // four samples: no copy can read it
            return FRG::Resources::ImageBuilder().SetExtent(8u, 4u).SetSamples(VK_SAMPLE_COUNT_4_BIT)
                .AddUsage(VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT).SetDebugName("msaa")
                .Build(Device(), Allocator()).MoveInto(extra);
        if (extraKind == "nosrc")   // MakeDepthTarget's default usage: no TRANSFER_SRC
        {
            auto plain = FRG::Resources::MakeDepthTarget(Device(), Allocator(), SetupPool(), {8u, 4u});
            if (!plain) return plain.GetError();
            extraDepth.emplace(std::move(plain).Value());
        }
        return Ok();
    }
    Result<void> ExecuteIteration(Frame& frame) override
    {
        const VkCommandBuffer cb = frame.CommandBuffer();
        VkCommandBufferBeginInfo begin{};
        begin.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
        vkBeginCommandBuffer(cb, &begin);
        const FRG::Resources::Image& d = depthTarget->image;
        FRG::Resources::TransitionImage(cb, d.Handle(), FRG::Resources::AspectFromFormat(d.Format()), depthTarget->layout,
                                        VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
        const VkClearDepthStencilValue depthValue{depth, 0u};
        const VkImageSubresourceRange depthRange{VK_IMAGE_ASPECT_DEPTH_BIT, 0u, 1u, 0u, 1u};
        vkCmdClearDepthStencilImage(cb, d.Handle(), VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &depthValue, 1u, &depthRange);
        FRG::Resources::TransitionImage(cb, d.Handle(), FRG::Resources::AspectFromFormat(d.Format()), VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                                        depthTarget->layout);
        FRG::Resources::TransitionImage(cb, colour->Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                                        VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
        const VkClearColorValue c{{static_cast<float>(frame.Index()) / 4.f, 0.5f, 2.f, 1.f}};
        const VkImageSubresourceRange colourRange{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
        vkCmdClearColorImage(cb, colour->Handle(), VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &c, 1u, &colourRange);
        FRG::Resources::TransitionImage(cb, colour->Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                                        VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
        FRG::Resources::TransitionImage(cb, frame.Target().Image(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                                        frame.Target().FinalLayout());
        vkEndCommandBuffer(cb);
        auto submitted = frame.Submit(cb);
        frame.Capture(d, depthTarget->layout, "depth");
        frame.Capture(*colour, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, "hdr");
        if (badNames)
        {
            frame.Capture(*colour, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, "hdr");        // asked twice
            frame.Capture(*colour, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, "HDR");        // the same file: Windows ignores case
            frame.Capture(*colour, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, "a/b");        // a folder
            frame.Capture(*colour, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, "");           // no name
        }
        if (extra) frame.Capture(*extra, VK_IMAGE_LAYOUT_GENERAL, "extra");                 // never used: refused first
        if (extraDepth) frame.Capture(extraDepth->image, extraDepth->layout, "extra");
        if (extraKind == "target") frame.Capture(*colour, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, "snap_FRAME0000");
        kept.push_back(frame.Captures().size());
        captured.push_back(frame.IsCaptured());
        return submitted;
    }
    float depth{0.5f};
    VkFormat colourFormat{VK_FORMAT_R16G16B16A16_SFLOAT};
    bool badNames{false};
    std::string extraKind;         // "msaa", "nosrc" or "target": one more request, which the run must refuse
    std::optional<FRG::Resources::Image> extra;
    std::optional<FRG::Resources::DepthTarget> extraDepth;
    std::optional<FRG::Resources::DepthTarget> depthTarget;
    std::optional<FRG::Resources::Image> colour;
    std::vector<size_t> kept;      // each frame's Captures().size(), after its requests
    std::vector<bool> captured;    // each frame's IsCaptured()
};

/// Runs a Snap into a folder of the test's own, emptied first; `seen` gets what the app recorded.
struct SnapRun final
{
    std::filesystem::path folder;
    std::vector<size_t> kept;
    std::vector<bool> captured;
    explicit SnapRun(std::string name) : folder{std::filesystem::temp_directory_path() / ("frg-test37-" + name)}
    {
        std::filesystem::remove_all(folder);
    }
    int Run(std::vector<std::string> args, const std::function<void(Snap&)>& prepare = {})
    {
        args.insert(args.begin(), "snap");
        std::vector<const char*> argv;
        for (const auto& a : args) argv.push_back(a.c_str());
        struct Kept final : Snap
        {
            SnapRun* run{nullptr};
            ~Kept() override { run->kept = kept; run->captured = captured; }
        };
        return RunApp([&] { auto app = std::make_unique<Kept>(); app->run = this; if (prepare) prepare(*app);
                            return std::unique_ptr<App>(std::move(app)); },
                      static_cast<int>(argv.size()), argv.data(), folder);
    }
    [[nodiscard]] std::string Read(const std::string& file) const
    {
        std::ifstream in(folder / "Output" / file);
        std::stringstream s; s << in.rdbuf();
        return s.str();
    }
};

int Count(const std::string& text, const std::string& what)
{
    int n = 0;
    for (size_t at = text.find(what); at != std::string::npos; at = text.find(what, at + 1)) ++n;
    return n;
}
} // namespace

TEST_SUITE("L37")
{

FRG_TEST("An app's log category is its name, with nothing to declare",
         "An app never sees the engine's macros (Lesson 05, Step 5), so it cannot write FRG_LOG_CATEGORY_FILE. App's own "
         "LogCategory() gives every member function of the app the category the app was named with.",
         "App::LogCategory() is given in Framework/App.hpp: it returns {name_}, the name the constructor kept; "
         "LogCategory(\"Other\") returns the one named.")
{
    Listen listen;
    const Probe probe;
    CHECK(probe.LogCategory().name == "Probe");
    CHECK(probe.LogCategory("Other").name == "Other");                  // one named on the spot, as in any engine class
    probe.Say();
    CHECK(listen.Lines("Probe") == std::vector<std::string>{"hello from a member function"});
}

FRG_TEST("RunSteps runs the steps in order, and stops at the first that fails",
         "An app's Setup is a list of named steps; a later one must not run on what an earlier one failed to make, and "
         "the log must say which step it was and how long the others took.",
         "Run each in turn, timing it. Success: log \"<what>: step k of n, <name>: T ms\". Failure: log \"<what> failed "
         "at step k of n, <name>: \" and the error's ToString(), once, and return the error with the context "
         "\"<what>: <name>\". Nothing after it runs.")
{
    Listen listen;
    std::vector<std::string> ran;
    auto step = [&](std::string name, bool ok) {
        return Step{name, [&ran, name, ok]() -> Result<void> {
            ran.push_back(name);
            return ok ? Ok() : Result<void>{Error{ErrorCode::NotSupported, name + " cannot"}};
        }};
    };
    CHECK(RunSteps("Empty", {}).HasValue());
    const Result<void> r = RunSteps("Setup", {step("device", true), step("geometry", false), step("pipeline", true)});
    CHECK(ran == std::vector<std::string>{"device", "geometry"});
    REQUIRE_FALSE(r.HasValue());
    CHECK(r.GetError().Code() == ErrorCode::NotSupported);
    REQUIRE(r.GetError().Frames().size() == 1u);
    CHECK(r.GetError().Frames()[0].what == "Setup: geometry");
    const auto lines = listen.Lines("Steps");
    REQUIRE(lines.size() == 2u);
    CHECK(lines[0].rfind("Setup: step 1 of 3, device: ", 0) == 0u);
    CHECK(lines[0].substr(lines[0].size() - 3u) == " ms");
    CHECK(lines[1].rfind("Setup failed at step 2 of 3, geometry: NotSupported: geometry cannot", 0) == 0u);
}

FRG_TEST("A failure inside nested steps is logged once, and carries every step's name",
         "Steps made of steps: the person reading the log needs the failure once, and the whole path to it.",
         "The innermost RunSteps logs it; one that receives a failure from a step that is itself RunSteps adds its "
         "context and does not log again (a thread_local flag, cleared by the outermost RunSteps).")
{
    Listen listen;
    const Result<void> r = RunSteps("Setup", {
        {"scene", [] { return RunSteps("Scene", {{"meshes", [] { return Ok(); }},
                                                  {"textures", [] { return Result<void>{Error{ErrorCode::FileNotFound, "rock.png"}}; }}}); }},
        {"never", [] { return Ok(); }},
    });
    REQUIRE_FALSE(r.HasValue());
    REQUIRE(r.GetError().Frames().size() == 2u);
    CHECK(r.GetError().Frames()[0].what == "Scene: textures");
    CHECK(r.GetError().Frames()[1].what == "Setup: scene");
    int failures = 0;
    for (const auto& l : listen.Lines("Steps")) failures += l.find("failed at") != std::string::npos ? 1 : 0;
    CHECK(failures == 1);
    CHECK(RunSteps("Again", {{"ok", [] { return Ok(); }}}).HasValue());   // the flag does not stick to the next run
}

FRG_TEST("The app's options reach its variables before Setup; a bad value stops the run with exit code 2",
         "An app declares its options once, in its constructor; the framework parses them with the standard ones, and "
         "a mistake on the command line must stop before any GPU work, saying what was wrong.",
         "Declare the standard options, then each OptionBinding's declare; Parse; on failure return 2. Then read the "
         "standard options and each binding's read, before Setup.")
{
    FRG_REQUIRE_GPU();
    ProbeRun run("options");
    run.prepare = [](Probe& p) { p.skipDevice = true; p.setupFails = true; };
    CHECK(run.Run({"--count", "7", "--scale", "2.5", "--loud", "--label", "hello", "--where", "a/b.png"}) == 1);
    CHECK(run.seen.count == 7u);
    CHECK(run.seen.scale == 2.5f);
    CHECK(run.seen.loud);
    CHECK(run.seen.label == "hello");
    CHECK(run.seen.where == "a/b.png");
    CHECK(run.cleaned);                                                    // Cleanup runs after a failed Setup too
    ProbeRun bad("bad-options");
    CHECK(bad.Run({"--colour", "purple"}) == 2);
    CHECK(bad.Run({"--count", "many"}) == 2);
    CHECK(bad.Run({"--no_such_option"}) == 2);
    CHECK(bad.iterations == 0);                                            // the app was made, and never run
    CHECK_FALSE(std::filesystem::exists(bad.folder / "Output"));          // nothing written: the run never started
}

FRG_TEST("A run writes its log, its summary and its capture into the output folder, replacing the last run's",
         "Every run leaves the same three files beside the app: what was logged, what was run on what, and the "
         "picture, so a run can be checked, and compared with one on another GPU.",
         "Make the folder, delete the old log, open a FileSink there and write the lines kept so far into it; after "
         "the frames, write <App>.run.txt (truncating it), and the capture as <App>_frameNNNN.png.")
{
    FRG_REQUIRE_GPU();
    ProbeRun run("files");
    REQUIRE(run.Run({"--frames", "2", "--width", "16", "--height", "8", "--label", "first"}) == 0);
    REQUIRE(run.Run({"--frames", "3", "--width", "16", "--height", "8", "--label", "second"}) == 0);
    const std::string log = run.Read("Probe.log");
    CHECK(Count(log, "--label second") >= 1);
    CHECK(Count(log, "--label first") == 0);                               // replaced, not appended to
    CHECK(Count(log, "Finished: ok, exit code 0") == 1);
    const std::string summary = run.Read("Probe.run.txt");
    CHECK(summary.find("app: Probe\n") != std::string::npos);
    CHECK(summary.find("gpu: ") != std::string::npos);
    CHECK(summary.find("frames run: 3\n") != std::string::npos);
    CHECK(summary.find("validation errors: 0\n") != std::string::npos);
    CHECK(summary.find("exit code: 0\n") != std::string::npos);
    CHECK(std::filesystem::exists(run.folder / "Output" / "Probe_frame0002.png"));   // the last frame, by default
    CHECK(run.iterations == 3);
}

FRG_TEST("The capture is the frame asked for, as the frame drew it",
         "A check of a picture is only as good as the picture: the right frame, every pixel, in RGBA order.",
         "Wait for the frame's fence; then one submission: the target from its final layout to TRANSFER_SRC, the copy "
         "into the capture buffer, back again, and the host-read barrier; then Invalidate and WritePng.")
{
    FRG_REQUIRE_GPU();
    ProbeRun run("capture");
    run.prepare = [](Probe& p) { p.colour = FRG::Common::Colours::Red; };
    REQUIRE(run.Run({"--frames", "3", "--capture_frame", "1", "--width", "8", "--height", "4", "--output_image",
                     (std::filesystem::temp_directory_path() / "frg-test37-capture" / "one.png").string()}) == 0);
    FRG::Common::Picture picture;
    REQUIRE(FRG::Common::ReadPng(run.folder / "one.png", picture));
    CHECK((picture.width == 8u && picture.height == 4u));
    // Frame 1: red turned round once, (b, r, g) = (0, 1, 0): green.
    for (size_t i = 0; i < picture.rgba.size(); i += 4u)
        REQUIRE((picture.rgba[i] == 0u && picture.rgba[i + 1] == 255u && picture.rgba[i + 2] == 0u && picture.rgba[i + 3] == 255u));
}

FRG_TEST("CaptureToRgba8 turns each format it reads into the PNG's RGBA, and refuses the rest",
         "A shadow map, an HDR image and a depth buffer are not 8-bit RGBA: before one can be looked at as a PNG, each "
         "texel becomes four bytes, and a format that cannot be shown is named, not written as noise.",
         "Given in Framework/Capture.hpp: 8-bit RGBA as stored, BGRA swapped, floats clamped to 0 to 1, R32_SFLOAT as "
         "grey, depth stretched from the nearest to the farthest, anything else NotSupported.")
{
    auto pixels = [](VkFormat format, const std::vector<uint8_t>& bytes, uint32_t w, uint32_t h) {
        auto made = FRG::Framework::CaptureToRgba8(format, std::span<const uint8_t>(bytes), w, h);
        REQUIRE_MESSAGE(made, NameOf(format) << ": " << (made ? "" : made.GetError().Detail()));
        return std::move(made).Value();
    };
    auto bytesOf = [](const auto& values) {
        std::vector<uint8_t> b(sizeof(values[0]) * values.size());
        std::memcpy(b.data(), values.data(), b.size());
        return b;
    };
    CHECK(pixels(VK_FORMAT_R8G8B8A8_UNORM, {1, 2, 3, 4}, 1u, 1u).rgba == std::vector<uint8_t>{1, 2, 3, 4});
    CHECK(pixels(VK_FORMAT_B8G8R8A8_SRGB, {1, 2, 3, 4}, 1u, 1u).rgba == std::vector<uint8_t>{3, 2, 1, 4});
    // 16-bit floats 1, 0.5 and 2 (clamped to 1); alpha -1 is written 255, as every float image's alpha is. Then 0 and
    // the smallest subnormal, 2^-24.
    CHECK(pixels(VK_FORMAT_R16G16B16A16_SFLOAT, bytesOf(std::vector<uint16_t>{0x3c00, 0x3800, 0x4000, 0xbc00}), 1u, 1u).rgba ==
          std::vector<uint8_t>{255, 128, 255, 255});
    CHECK(FRG::Framework::HalfToFloat(0x0001) == std::ldexp(1.f, -24));
    CHECK(FRG::Framework::HalfToFloat(0x3555) == doctest::Approx(1.f / 3.f).epsilon(0.001));
    CHECK(pixels(VK_FORMAT_R32G32B32A32_SFLOAT, bytesOf(std::vector<float>{0.f, 0.25f, 1.5f, 0.f}), 1u, 1u).rgba ==
          std::vector<uint8_t>{0, 64, 255, 255});                                                 // alpha 0 written 255
    CHECK(pixels(VK_FORMAT_R8G8B8A8_UNORM, {9, 9, 9, 0}, 1u, 1u).rgba == std::vector<uint8_t>{9, 9, 9, 0});   // 8 bits: kept
    CHECK(pixels(VK_FORMAT_R32_SFLOAT, bytesOf(std::vector<float>{0.2f}), 1u, 1u).rgba == std::vector<uint8_t>{51, 51, 51, 255});
    // Depth: 0.25, 0.5 and 0.75 stretched to black, mid-grey and white; the range is kept.
    const auto stretched = pixels(VK_FORMAT_D32_SFLOAT, bytesOf(std::vector<float>{0.25f, 0.5f, 0.75f}), 3u, 1u);
    CHECK(stretched.rgba == std::vector<uint8_t>{0, 0, 0, 255, 128, 128, 128, 255, 255, 255, 255, 255});
    CHECK((stretched.depth && stretched.nearest == 0.25f && stretched.farthest == 0.75f));
    CHECK(pixels(VK_FORMAT_D32_SFLOAT_S8_UINT, bytesOf(std::vector<float>{0.5f, 0.5f}), 2u, 1u).rgba ==
          std::vector<uint8_t>{128, 128, 128, 255, 128, 128, 128, 255});                          // one depth: that depth
    CHECK(pixels(VK_FORMAT_D16_UNORM, bytesOf(std::vector<uint16_t>{0, 65535}), 2u, 1u).rgba ==
          std::vector<uint8_t>{0, 0, 0, 255, 255, 255, 255, 255});
    // D24: the top 8 bits are undefined in a copy, and ignored; 0x800000 of 0xffffff is just over a half.
    CHECK(pixels(VK_FORMAT_D24_UNORM_S8_UINT, bytesOf(std::vector<uint32_t>{0xab800000u, 0xcd800000u}), 2u, 1u).rgba ==
          std::vector<uint8_t>{128, 128, 128, 255, 128, 128, 128, 255});
    auto refused = FRG::Framework::CaptureToRgba8(VK_FORMAT_R32_UINT, {}, 1u, 1u);
    REQUIRE_FALSE(refused);
    CHECK(refused.GetError().Code() == ErrorCode::NotSupported);
    CHECK(refused.GetError().Detail().find("VK_FORMAT_R32_UINT cannot be captured: the formats captured are") == 0u);
    const std::vector<uint8_t> three{1, 2, 3};
    auto short_ = FRG::Framework::CaptureToRgba8(VK_FORMAT_R8G8B8A8_UNORM, std::span<const uint8_t>(three), 1u, 1u);
    REQUIRE_FALSE(short_);
    CHECK(short_.GetError().Code() == ErrorCode::InvalidArgument);
}

FRG_TEST("Frame::Capture writes the app's own images after the captured frame, beside the target",
         "A shadow map or a compute shader's output is checked by looking at it: the run writes it as a PNG next to the "
         "frame, from the same frame, and the summary lists it.",
         "Construct the captured frame's Frame with captured = true. After CaptureTarget, call CaptureImage for each of "
         "frame.Captures() into OutputFolder() / (name + \".png\"), and add a line \"capture: <file>\" for each.")
{
    FRG_REQUIRE_GPU();
    SnapRun run("snap");
    REQUIRE(run.Run({"--frames", "3", "--capture_frame", "1", "--width", "8", "--height", "8"}) == 0);
    CHECK(run.captured == std::vector<bool>{false, true, false});
    CHECK(run.kept == std::vector<size_t>{0u, 2u, 0u});                  // only the captured frame keeps its requests
    const std::filesystem::path out = run.folder / "Output";
    FRG::Common::Picture depth, hdr;
    REQUIRE(FRG::Common::ReadPng(out / "depth.png", depth));
    REQUIRE(FRG::Common::ReadPng(out / "hdr.png", hdr));
    CHECK((depth.width == 8u && depth.height == 4u && hdr.width == 8u && hdr.height == 4u));
    for (size_t i = 0; i < depth.rgba.size(); i += 4u)                   // one depth, 0.5: grey 128
        REQUIRE((depth.rgba[i] == 128u && depth.rgba[i + 1] == 128u && depth.rgba[i + 2] == 128u && depth.rgba[i + 3] == 255u));
    for (size_t i = 0; i < hdr.rgba.size(); i += 4u)                     // frame 1: (0.25, 0.5, 2 clamped to 1, 1)
        REQUIRE((hdr.rgba[i] == 64u && hdr.rgba[i + 1] == 128u && hdr.rgba[i + 2] == 255u && hdr.rgba[i + 3] == 255u));
    const std::string summary = run.Read("Snap.run.txt");
    CHECK(summary.find("capture: " + (out / "Snap_frame0001.png").generic_string() + "\n") != std::string::npos);
    CHECK(summary.find("capture: " + (out / "depth.png").generic_string() + "\n") != std::string::npos);
    CHECK(summary.find("capture: " + (out / "hdr.png").generic_string() + "\n") != std::string::npos);
    CHECK(summary.find("validation errors: 0\n") != std::string::npos);
    CHECK(Count(run.Read("Snap.log"), "Captured 'depth' (VK_FORMAT_") == 1);
}

FRG_TEST("Frame::Capture refuses a bad name, and a format it cannot read fails the run",
         "A name with a folder in it would write outside the output folder, and two requests of one name would leave "
         "only the second: both are bugs. A format the capture cannot show is an error the run reports.",
         "Given: Frame::Capture asserts and keeps nothing. Your runner returns CaptureImage's NotSupported, so the run "
         "ends with exit code 1.")
{
    FRG_REQUIRE_GPU();
    {
        int refusals = 0;
        FRG::Core::SetAssertHandler([&](const FRG::Core::AssertionInfo&) { ++refusals; });
        SnapRun run("snap-names");
        const int code = run.Run({"--frames", "1", "--width", "8", "--height", "8"}, [](Snap& s) { s.badNames = true; });
        FRG::Core::SetAssertHandler(nullptr);
        CHECK(code == 0);
        CHECK(refusals == 4);
        CHECK(run.kept == std::vector<size_t>{2u});
    }
    SnapRun run("snap-format");
    CHECK(run.Run({"--frames", "1", "--width", "8", "--height", "8"}, [](Snap& s) { s.colourFormat = VK_FORMAT_R32_UINT; }) == 1);
    CHECK(Count(run.Read("Snap.log"), "the capture 'hdr': VK_FORMAT_R32_UINT cannot be captured: the formats captured are") == 1);
    CHECK(run.Read("Snap.run.txt").find("exit code: 1\n") != std::string::npos);
}

FRG_TEST("Capture names are refused up front: folders, the characters and names Windows forbids, the target's own file",
         "A capture's name becomes a file on the learner's machine. One that Windows refuses would fail only when the "
         "file is written, after the frame; one equal to the target's capture, in any case, would overwrite it.",
         "Given: CaptureNameProblem, and CaptureFileFor comparing whole paths with the case ignored.")
{
    for (const char* bad : {"", ".", "..", "a/b", "a\\b", "c:x", "a<b", "a>b", "a\"b", "a|b", "what?", "a*", "tab\there",
                            "CON", "nul", "Aux.depth", "prn", "COM1", "lpt9", "con ", "NUL .x", "CONIN$", "conout$.x"})
        CHECK_MESSAGE(!FRG::Framework::CaptureNameProblem(bad).empty(), "\"" << bad << "\" accepted");
    for (const char* good : {"depth", "shadow-map", "hdr_1", "console", "com10", "lpt0", "a.b", "Depth", "con x", "conin"})
        CHECK_MESSAGE(FRG::Framework::CaptureNameProblem(good).empty(), "\"" << good << "\": " << FRG::Framework::CaptureNameProblem(good));
    const std::filesystem::path folder = std::filesystem::temp_directory_path() / "frg-test37-names" / "Output";
    FRG::Framework::CaptureRequest request;
    request.name = "snap_FRAME0000";
    auto same = FRG::Framework::CaptureFileFor(folder, request, folder / "Snap_frame0000.png");
    REQUIRE_FALSE(same);
    CHECK(same.GetError().Code() == ErrorCode::InvalidArgument);
    request.name = "depth";
    CHECK_FALSE(FRG::Framework::CaptureFileFor(folder, request, folder / ".." / "Output" / "DEPTH.png"));   // --output_image
    auto other = FRG::Framework::CaptureFileFor(folder, request, folder / "Snap_frame0000.png");
    REQUIRE(other);
    CHECK(*other == folder / "depth.png");
}

FRG_TEST("Frame::Capture refuses an image a copy cannot read, and a name that is the target's file",
         "Without the validation layer, a copy of a multisampled image, or of one made without TRANSFER_SRC usage, still "
         "runs and writes undefined texels: the capture must refuse it, not report it captured. And a request named "
         "like the frame's own capture must not overwrite it.",
         "Given: CaptureImage's two checks. Your runner calls CaptureFileFor before CaptureImage, and returns either's error.")
{
    FRG_REQUIRE_GPU();
    struct Case { const char* kind; const char* said; };
    for (const Case c : {Case{"msaa", "the capture 'extra': the image has 4 samples, and a copy needs 1"},
                         Case{"nosrc", "the capture 'extra': the image was made without TRANSFER_SRC usage"},
                         Case{"target", "the capture 'snap_FRAME0000' would be written to"}})
        for (const char* validation : {"true", "false"})
        {
            SnapRun run(std::string("snap-") + c.kind + "-" + validation);
            CHECK_MESSAGE(run.Run({"--frames", "1", "--width", "8", "--height", "8", "--validation", validation},
                                  [&](Snap& s) { s.extraKind = c.kind; }) == 1, c.kind << ", validation " << validation);
            const std::string log = run.Read("Snap.log");
            CHECK_MESSAGE(Count(log, c.said) == 1, c.kind << ": " << log);
            CHECK_MESSAGE(Count(log, "Captured 'extra'") + Count(log, "Captured 'snap_FRAME0000'") == 0, c.kind);
            CHECK(Count(log, "ERROR    Validation") == 0);
            CHECK(Count(run.Read("Snap.run.txt"), "capture: ") == 3);   // the target, depth and hdr; nothing after
        }
}

FRG_TEST("After CreateDevice, the app's accessors give what it made",
         "An app reaches everything CreateDevice made through these: the device for its pipelines, the allocator for its "
         "buffers, the setup pool for its uploads, the target's size for its viewport, ShaderPath for its shaders.",
         "Each returns what State holds, once CreateDevice has made it: the target's format and size from the first "
         "TargetImage, the viewport over the whole target with depth 0 to 1, ShaderPath inside the app's Source folder. "
         "The offscreen target reports the usage it was made with: colour attachment, storage, sampled, transfer "
         "source and destination.")
{
    FRG_REQUIRE_GPU();
    ProbeRun run("accessors");
    run.prepare = [](Probe& p) { p.readAccessors = true; };
    REQUIRE(run.Run({"--frames", "1", "--width", "24", "--height", "16"}) == 0);
    const Probe::Reached& r = run.reached;
    CHECK(r.instance);
    CHECK(r.device);
    CHECK(r.pool);
    CHECK_MESSAGE(r.allocations >= 1u, "the allocator holds no allocation, though the offscreen target was made with it");
    CHECK(r.graphics);
    CHECK(r.targets == 1u);
    CHECK(r.format == VK_FORMAT_R8G8B8A8_UNORM);
    CHECK(r.usage == (VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_SAMPLED_BIT |
                      VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT));
    CHECK((r.extent.width == 24u && r.extent.height == 16u));
    CHECK((r.width == 24u && r.height == 16u));
    CHECK((r.viewport.x == 0.f && r.viewport.y == 0.f && r.viewport.width == 24.f && r.viewport.height == 16.f));
    CHECK((r.viewport.minDepth == 0.f && r.viewport.maxDepth == 1.f));
    CHECK((r.scissor.offset.x == 0 && r.scissor.offset.y == 0 && r.scissor.extent.width == 24u && r.scissor.extent.height == 16u));
    CHECK_MESSAGE(r.shader.size() >= 22u, r.shader);
    CHECK_MESSAGE(r.shader.substr(r.shader.size() - 22u) == "/Source/Shaders/x.vert", r.shader);
    CHECK_MESSAGE(r.output == (run.folder / "Output").generic_string(), r.output);
}

FRG_TEST("The window path acquires, presents and captures on a headless surface",
         "With --window the frames go to a swapchain: acquired, drawn, presented. This machine has no display, so the "
         "same path runs on VK_EXT_headless_surface; a swapchain's BGRA texels must come out of the capture as RGBA.",
         "--headless_surface makes the surface with vkCreateHeadlessSurfaceEXT instead of GLFW; everything after it "
         "is the window path. Swap the red and blue bytes of a B8G8R8A8 target before WritePng. A swapchain's "
         "TargetImage reports its own usage: a colour attachment and a transfer source, not a storage image. With "
         "frames in flight, each slot acquires with its own semaphore.")
{
    FRG_REQUIRE_GPU();
    {   // a driver without VK_EXT_headless_surface cannot run this path: say so rather than fail
        uint32_t n = 0u; vkEnumerateInstanceExtensionProperties(nullptr, &n, nullptr);
        std::vector<VkExtensionProperties> all(n); vkEnumerateInstanceExtensionProperties(nullptr, &n, all.data());
        bool found = false;
        for (uint32_t i = 0u; i < n; ++i) found = found || std::string(all[i].extensionName) == "VK_EXT_headless_surface";
        if (!found) { MESSAGE("this Vulkan has no VK_EXT_headless_surface: the window path is not run here"); return; }
    }
    ProbeRun run("window");
    run.prepare = [](Probe& p) { p.colour = FRG::Common::Colours::Red; p.readAccessors = true; };
    REQUIRE(run.Run({"--frames", "4", "--capture_frame", "0", "--width", "16", "--height", "16", "--headless_surface"}) == 0);
    const VkImageUsageFlags usage = run.reached.usage;
    CHECK((usage & VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT) != 0u);
    CHECK((usage & VK_IMAGE_USAGE_TRANSFER_SRC_BIT) != 0u);
    CHECK_MESSAGE((usage & VK_IMAGE_USAGE_STORAGE_BIT) == 0u, "a swapchain target reports the offscreen target's usage");
    FRG::Common::Picture picture;
    REQUIRE(FRG::Common::ReadPng(run.folder / "Output" / "Probe_frame0000.png", picture));
    CHECK((picture.rgba[0] == 255u && picture.rgba[1] == 0u && picture.rgba[2] == 0u));   // red, not blue
    CHECK(run.iterations == 4);
    CHECK(run.Read("Probe.run.txt").find("validation errors: 0\n") != std::string::npos);
    // The same path with three frames in flight: an acquire semaphore per slot.
    ProbeRun three("window3");
    three.prepare = [](Probe& p) { p.inFlight = 3u; p.colour = FRG::Common::Colours::Red; };
    REQUIRE(three.Run({"--frames", "7", "--capture_frame", "4", "--width", "16", "--height", "16", "--headless_surface"}) == 0);
    CHECK(three.slots == std::vector<uint32_t>{0u, 1u, 2u, 0u, 1u, 2u, 0u});
    REQUIRE(FRG::Common::ReadPng(three.folder / "Output" / "Probe_frame0004.png", picture));
    CHECK((picture.rgba[0] == 0u && picture.rgba[1] == 255u && picture.rgba[2] == 0u));   // frame 4: red turned round once more than frame 3's red: green
    const std::string summary = three.Read("Probe.run.txt");
    CHECK_MESSAGE(summary.find("frames in flight: 3, waits: 4\n") != std::string::npos, summary);
    CHECK_MESSAGE(summary.find("validation errors: 0\n") != std::string::npos, summary);
}

FRG_TEST("A frame submits exactly once",
         "The frame's fence is signalled by its one submission and waited on before the next frame: none would wait "
         "forever, two would signal a fence already in use.",
         "Submit refuses a second call (InvalidArgument) without submitting; the runner fails a frame whose "
         "ExecuteIteration did not Submit once.")
{
    FRG_REQUIRE_GPU();
    ProbeRun twice("twice");
    twice.prepare = [](Probe& p) { p.submissions = 2; };
    CHECK(twice.Run({"--frames", "2", "--width", "8", "--height", "8"}) == 0);
    CHECK(twice.secondSubmit == -1);
    ProbeRun never("never");
    never.prepare = [](Probe& p) { p.submissions = 0; };
    CHECK(never.Run({"--frames", "2", "--width", "8", "--height", "8"}) == 1);
    CHECK(never.Read("Probe.log").find("ExecuteIteration must Submit exactly once; frame 0 submitted 0 times") != std::string::npos);
    CHECK(never.iterations == 1);
    CHECK(never.cleaned);
}

FRG_TEST("With frames in flight, frame N uses slot N % slots, and the run waits only to reuse a slot",
         "An app that keeps per-frame data once per slot indexes it by Slot(); the CPU runs ahead of the GPU by up to "
         "the slot count, and waits only when a slot's last frame may still be running.",
         "MakeFrameResources and MakeTargets make one command buffer, fence and (offscreen) target per slot; RunFrames "
         "asks the FrameRing for the slot and for the frame to wait for, waits only then, and gives the Frame its slot. "
         "After the loop every slot's last frame is waited for, and the summary says the slots and the waits.")
{
    FRG_REQUIRE_GPU();
    ProbeRun three("inflight3");
    three.prepare = [](Probe& p) { p.inFlight = 3u; p.readAccessors = true; };
    REQUIRE(three.Run({"--frames", "7", "--width", "8", "--height", "8"}) == 0);
    CHECK(three.iterations == 7);
    CHECK(three.slotCount == 3u);
    CHECK(three.slots == std::vector<uint32_t>{0u, 1u, 2u, 0u, 1u, 2u, 0u});
    CHECK_MESSAGE(three.reached.targets == 3u, "three slots without a window need three offscreen targets");
    {   // three images, not one image three times: two frames in flight must not write the same image
        std::vector<VkImage> images = three.reached.images;
        std::sort(images.begin(), images.end());
        CHECK_MESSAGE(std::unique(images.begin(), images.end()) - images.begin() == 3, "the slots' targets share an image");
    }
    CHECK_MESSAGE(three.targetIndices == three.slots, "a frame draws into its own slot's target");
    // Frames 3 to 6 reuse a slot whose frame was submitted and not waited for: four waits, no more.
    const std::string summary = three.Read("Probe.run.txt");
    CHECK_MESSAGE(summary.find("frames in flight: 3, waits: 4\n") != std::string::npos, summary);
    CHECK_MESSAGE(summary.find("frames run: 7\n") != std::string::npos, summary);
    CHECK_MESSAGE(summary.find("validation errors: 0\n") != std::string::npos, summary);
    ProbeRun one("inflight1");   // left at 1: one slot, and the summary as it has always been
    REQUIRE(one.Run({"--frames", "3", "--width", "8", "--height", "8"}) == 0);
    CHECK(one.slotCount == 1u);
    CHECK(one.slots == std::vector<uint32_t>{0u, 0u, 0u});
    CHECK(one.Read("Probe.run.txt").find("frames in flight") == std::string::npos);
}

FRG_TEST("With frames in flight, the capture is still the frame asked for",
         "The frame after the captured one may already be on its way: the capture must wait for the captured frame "
         "itself, and read its slot's target.",
         "When the frame is the captured one, wait for its own fence (the slot's), then CaptureTarget on the target "
         "it drew into.")
{
    FRG_REQUIRE_GPU();
    ProbeRun run("inflight-capture");
    run.prepare = [](Probe& p) { p.inFlight = 2u; p.colour = FRG::Common::Colours::Red; };
    REQUIRE(run.Run({"--frames", "5", "--capture_frame", "3", "--width", "8", "--height", "4"}) == 0);
    FRG::Common::Picture picture;
    REQUIRE(FRG::Common::ReadPng(run.folder / "Output" / "Probe_frame0003.png", picture));
    // Frame 3, on slot 1: red turned round three times, (1, 0, 0) to (0, 1, 0) to (0, 0, 1) to (1, 0, 0): red. Slot 0's
    // target holds frame 2's blue, so a capture of the wrong slot's target shows.
    for (size_t i = 0; i < picture.rgba.size(); i += 4u)
        REQUIRE((picture.rgba[i] == 255u && picture.rgba[i + 1] == 0u && picture.rgba[i + 2] == 0u && picture.rgba[i + 3] == 255u));
    CHECK(run.Read("Probe.run.txt").find("validation errors: 0\n") != std::string::npos);
}

FRG_TEST("Data kept once per slot is not overwritten while its frame is in flight",
         "Per-frame data an app changes every frame (a uniform buffer, say) is written by the CPU while earlier frames "
         "still run. Kept once per slot and indexed by Slot(), each frame reads its own; the validation layer does not "
         "see a CPU write, so only the numbers show the mistake (Lesson 37, Step 2).",
         "The framework's part: ExecuteIteration of frame N starts only after the frame that last used slot "
         "N % slots has finished, so that slot's copy is free to write.")
{
    FRG_REQUIRE_GPU();
    for (const uint32_t slots : {2u, 3u})
    {
        std::vector<uint32_t> read;
        const std::filesystem::path folder = std::filesystem::temp_directory_path() / ("frg-test37-stamp" + std::to_string(slots));
        std::filesystem::remove_all(folder);
        const std::string inFlight = std::to_string(slots);
        std::vector<const char*> argv{"stamp", "--frames", "12", "--width", "8", "--height", "8"};
        struct Kept final : Stamp { std::vector<uint32_t>* out{nullptr}; ~Kept() override { *out = read; } };
        const int code = RunApp([&] { auto app = std::make_unique<Kept>(); app->inFlight = slots; app->out = &read;
                                      return std::unique_ptr<App>(std::move(app)); },
                                static_cast<int>(argv.size()), argv.data(), folder);
        REQUIRE(code == 0);
        REQUIRE(read.size() == 12u);
        for (uint32_t f = 0u; f < 12u; ++f)
            CHECK_MESSAGE(read[f] == f, slots << " slots: frame " << f << " read " << read[f]);
    }
}

FRG_TEST("SetFramesInFlight refuses 0 and more than kMaxFramesInFlight",
         "A slot count of 0 would run nothing, and one past the limit is a mistake: both are bugs, reported at once.",
         "SetFramesInFlight is given: it calls AssertionFailed for 0, for more than kMaxFramesInFlight, and after "
         "CreateDevice, and stores the count otherwise.")
{
    struct Asks final : App
    {
        Asks() : App("Asks", "asks for slots") {}
        Result<void> Setup() override { return Ok(); }
        Result<void> ExecuteIteration(Frame&) override { return Ok(); }
        void Ask(uint32_t frames) { SetFramesInFlight(frames); }
    };
    int refusals = 0;
    FRG::Core::SetAssertHandler([&](const FRG::Core::AssertionInfo&) { ++refusals; });
    Asks app;
    app.Ask(0u);
    app.Ask(App::kMaxFramesInFlight + 1u);
    CHECK(refusals == 2);
    CHECK(app.FramesInFlight() == 1u);
    app.Ask(App::kMaxFramesInFlight);
    CHECK(refusals == 2);
    CHECK(app.FramesInFlight() == App::kMaxFramesInFlight);
    FRG::Core::SetAssertHandler(nullptr);
}

FRG_TEST("A validation error makes the run fail, and the summary counts it",
         "A run the validation layer objected to is not a passing run, even if every call returned success.",
         "Count, with a sink of your own, every thread's Validation records at Error or above, and read the count once the app is destroyed; more than none: exit code 1.")
{
    FRG_REQUIRE_GPU();
    ProbeRun run("layer");
    run.prepare = [](Probe& p) { p.wrongLayout = true; };   // leaves the target in GENERAL, not TRANSFER_SRC_OPTIMAL
    CHECK(run.Run({"--frames", "1", "--width", "8", "--height", "8"}) == 1);
    const std::string summary = run.Read("Probe.run.txt");
    CHECK(summary.find("validation errors: 0\n") == std::string::npos);
    CHECK(summary.find("exit code: 1\n") != std::string::npos);
}

FRG_TEST("--gpu chooses by index or by part of the name; one that matches none lists the GPUs",
         "A machine with two GPUs runs the app on the one asked for; a typing mistake must say what was there.",
         "All digits: the index. Otherwise: the first GPU whose name contains the text, case ignored. None: "
         "NoSuitableDevice, \"no GPU matches --gpu X; the GPUs: 0: ...\".")
{
    FRG_REQUIRE_GPU();
    VkPhysicalDeviceProperties p{};
    {
        const FRG::Test::Gpu gpu = FRG::Test::MakeGpu();
        vkGetPhysicalDeviceProperties(gpu.device.PhysicalHandle(), &p);
    }
    std::string part = std::string(p.deviceName).substr(0, 4u);
    for (char& c : part) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    ProbeRun run("gpu");
    CHECK(run.Run({"--gpu", "0", "--width", "8", "--height", "8"}) == 0);
    CHECK(run.Run({"--gpu", part, "--width", "8", "--height", "8"}) == 0);
    CHECK(run.Run({"--gpu", "no such gpu anywhere", "--width", "8", "--height", "8"}) == 1);
    CHECK(run.Read("Probe.log").find("no GPU matches --gpu no such gpu anywhere; the GPUs: 0: " + std::string(p.deviceName)) != std::string::npos);
}

} // TEST_SUITE
