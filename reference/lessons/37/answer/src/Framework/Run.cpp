#include "Pch.hpp"   // the standard library, for this module (frg/src/Framework/Pch.hpp)
#include <Framework/Capture.hpp>
#include <Framework/Run.hpp>
#include <Presentation/FrameRing.hpp>
#include <Common/Png.hpp>
#include <Core/Log.hpp>
#include <Devices/PhysicalDevice.hpp>
#include <Core/VkNames.hpp>
#if defined(FRG_HAS_GLFW)
#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>
#endif

using namespace FRG::Core;
using namespace FRG::Devices;
using namespace FRG::Resources;
using namespace FRG::Commands;

namespace FRG::Framework
{
//@@ step 17
// App's friend: it reads and writes the app's private parts. Each function is one part of a run.
class AppRunner final
{
public:
    [[nodiscard]] static std::optional<int> ParseCommandLine(App& app, int argc, const char* const* argv);
    [[nodiscard]] static Result<std::shared_ptr<FileSink>> OpenOutput(App& app, const MemorySink& early);
    [[nodiscard]] static Result<void> RunFrames(App& app, std::ostringstream& summary, uint64_t& framesRun);
    [[nodiscard]] static Result<void> CaptureTarget(App::State& s, const TargetImage& target, const std::filesystem::path& file);
    [[nodiscard]] static int Run(const std::function<std::unique_ptr<App>()>& make, int argc, const char* const* argv,
                                 const std::filesystem::path& appFolder);
};

namespace
{
constexpr LogCategoryName kCategory{"Framework"};

Error Report(Error error)
{
    LogError() << kCategory << error << End();
    return error;
}

std::string Version(uint32_t packed)
{
    return std::to_string(VK_API_VERSION_MAJOR(packed)) + "." + std::to_string(VK_API_VERSION_MINOR(packed)) + "." +
           std::to_string(VK_API_VERSION_PATCH(packed));
}
} // namespace

std::optional<int> AppRunner::ParseCommandLine(App& app, int argc, const char* const* argv)
{
    StandardOptions& o = app.standard_;
    Arguments args(app.Name(), app.Brief());
    args.AddOption("frames", "How many frames ExecuteIteration runs; with --window, 0 runs until the window is closed", o.frames)
        .AddOption("output_folder", "Where the log, the run summary and the captures go; unset, the app's Output folder", ArgumentType::Path)
        .AddOption("output_image", "Write the capture exactly here; unset, <App>_frameNNNN.png in the output folder", ArgumentType::Path)
        .AddOption("capture_frame", "Which frame is captured; -1, the last", o.captureFrame)
        .AddOption("width", "The target's width", o.width)
        .AddOption("height", "The target's height", o.height)
        .AddFlag("window", "Draw into a window, presenting each frame")
        .AddFlag("headless_surface", "The window path without a display: a swapchain on VK_EXT_headless_surface")
        .AddOption("gpu", "Run on the GPU whose name contains this (case ignored), or of this index (--list_gpus)", ArgumentType::Text)
        .AddFlag("list_gpus", "List the GPUs, then stop")
        .AddOption("validation", "The validation layer", true)
        .AddOption("sync_validation", "The validation layer's synchronization checks", true);
    for (const OptionBinding& b : app.options_)
        b.declare(args);                                  // the app's own options, after the standard ones
    auto parsed = args.Parse(argc, argv);
    if (!parsed)
        return 2;                                         // Parse logged why
    if (parsed->HelpRequested())
    {
        std::printf("%s", args.Help().c_str());
        return 0;
    }
    o.frames = parsed->Get<uint32_t>("frames");
    if (parsed->Has("output_folder")) o.outputFolder = parsed->Get<std::filesystem::path>("output_folder");
    if (parsed->Has("output_image")) o.outputImage = parsed->Get<std::filesystem::path>("output_image");
    o.captureFrame = parsed->Get<int64_t>("capture_frame");
    o.width = parsed->Get<uint32_t>("width");
    o.height = parsed->Get<uint32_t>("height");
    o.window = parsed->Get<bool>("window");
    o.headlessSurface = parsed->Get<bool>("headless_surface");
    if (parsed->Has("gpu")) o.gpu = parsed->Get<std::string>("gpu");
    o.listGpus = parsed->Get<bool>("list_gpus");
    o.validation = parsed->Get<bool>("validation");
    o.syncValidation = parsed->Get<bool>("sync_validation");
    for (const OptionBinding& b : app.options_)
        b.read(*parsed);                                  // into the app's variables, before Setup
    if (o.width == 0u || o.height == 0u)
    {
        LogError() << kCategory << "--width and --height must be at least 1" << End();
        return 2;
    }
    if (o.frames == 0u && !o.window)
    {
        LogError() << kCategory << "--frames 0 runs until the window is closed: it needs --window" << End();
        return 2;
    }
    if (o.listGpus)
    {
        auto instance = InstanceBuilder().SetApplicationName(app.Name()).SetValidation(false).Build();
        if (!instance)
            return 1;
        const std::vector<VkPhysicalDevice> gpus = instance->EnumeratePhysicalDevices();
        for (size_t i = 0; i < gpus.size(); ++i)
        {
            VkPhysicalDeviceProperties p{};
            vkGetPhysicalDeviceProperties(gpus[i], &p);
            std::printf("%zu: %s, %s, Vulkan %s, driver %u\n", i, p.deviceName, std::string(NameOf(p.deviceType)).c_str(),
                        Version(p.apiVersion).c_str(), p.driverVersion);
        }
        return 0;
    }
    return std::nullopt;                                  // go on: run the app
}
//@@ end

//@@ step 18
Result<std::shared_ptr<FileSink>> AppRunner::OpenOutput(App& app, const MemorySink& early)
{
    const std::filesystem::path folder = app.OutputFolder();
    std::error_code ignored;
    std::filesystem::create_directories(folder, ignored);
    const std::filesystem::path path = folder / (app.Name() + ".log");
    std::filesystem::remove(path, ignored);               // FileSink appends: each run replaces the last one's log
    auto file = std::make_shared<FileSink>(path);
    if (!file->IsOpen())
    {
        Error error{ErrorCode::FileNotFound, "cannot write the log file " + path.generic_string()};
        LogError() << kCategory << error << End();
        return error;
    }
    for (const LogRecord& record : early.Records())
        file->Write(record);                              // every line logged before the folder was known
    return file;
}
//@@ end

//@@ step 19
Result<void> AppRunner::RunFrames(App& app, std::ostringstream& summary, uint64_t& framesRun)
{
    App::State& s = *app.state_;
    const StandardOptions& o = app.standard_;
    const uint64_t captured = o.captureFrame >= 0 ? static_cast<uint64_t>(o.captureFrame) : (o.frames > 0u ? o.frames - 1u : 0u);
    if (o.captureFrame >= 0 && o.frames > 0u && captured >= o.frames)
        LogWarning() << kCategory << "--capture_frame " << o.captureFrame << " is past the last frame: nothing is captured" << End();
    Presentation::FrameRing ring(app.framesInFlight_);
    std::vector<bool> running(ring.Slots(), false);       // a slot whose frame was submitted and not yet waited for
    // Waits for the frame a slot last ran, if it may still be running; a frame counts as run once it has finished.
    auto finish = [&](uint32_t slot, bool reuse) -> Result<void> {
        if (!running[slot])
            return Ok();
        const auto start = std::chrono::steady_clock::now();
        if (auto waited = s.fences[slot].Wait(); !waited) return waited.GetError();
        if (reuse)                                        // only the waits that hold the CPU back are the ring's
            ring.RecordWait(static_cast<uint64_t>(
                std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now() - start).count()));
        running[slot] = false;
        ++framesRun;
        return Ok();
    };
    for (uint64_t f = 0u; o.frames == 0u || f < o.frames; ++f)
    {
#if defined(FRG_HAS_GLFW)
        if (s.window != nullptr)
        {
            glfwPollEvents();
            while (glfwGetWindowAttrib(s.window, GLFW_ICONIFIED) && !glfwWindowShouldClose(s.window))
                glfwWaitEvents();                         // minimised: the window is 0 x 0, so no image until it is back
            if (glfwWindowShouldClose(s.window))
                break;                                    // the person closed the window: the run ends, successfully
        }
#endif
        // The slot's last frame has finished before this one touches anything that frame used (FrameRing, Lesson 37):
        // with one slot, the frame before; the first frame of each slot waits for nothing.
        const uint32_t slot = ring.SlotFor(f);
        bool hasPrevious = false;
        static_cast<void>(ring.FrameToWaitFor(f, hasPrevious));
        if (hasPrevious)
            if (auto done = finish(slot, true); !done) return done.GetError();
        if (auto reset = s.fences[slot].Reset(); !reset) return reset.GetError();
        uint32_t index = slot;                            // without a window, the slot's own target
        if (s.swapchain)
        {
            const VkResult got = vkAcquireNextImageKHR(s.device->Handle(), s.swapchain->Handle(), UINT64_MAX, s.acquired[slot].Handle(),
                                                       VK_NULL_HANDLE, &index);
            if (got != VK_SUCCESS && got != VK_SUBOPTIMAL_KHR)
                return Report(Error{ErrorCode::VulkanCallFailed, "vkAcquireNextImageKHR", got});
        }
        vkResetCommandBuffer(s.frameCommands[slot], 0u);
        Frame frame(f, s.frameCommands[slot], s.targets[index], s.swapchain ? s.acquired[slot].Handle() : VK_NULL_HANDLE,
                    s.swapchain ? s.readyToPresent[index].Handle() : VK_NULL_HANDLE, s.fences[slot].Handle(),
                    s.device->GraphicsQueue().Handle(), slot, ring.Slots(), f == captured);
        Result<void> drawn = app.ExecuteIteration(frame);
        if (drawn && frame.SubmitCount() != 1u)
            drawn = Report(Error{ErrorCode::InvalidArgument, "ExecuteIteration must Submit exactly once; frame " + std::to_string(f) +
                                                             " submitted " + std::to_string(frame.SubmitCount()) + " times"});
        if (!drawn)                                       // the fence left as it is: a ValidationFailed submit still runs
            return drawn.GetError();
        running[slot] = true;
        if (f == captured)
        {
            if (auto done = finish(slot, false); !done) return done.GetError();   // the capture reads what the frame drew
            char name[32];
            std::snprintf(name, sizeof name, "_frame%04llu.png", static_cast<unsigned long long>(f));
            const std::filesystem::path png = o.outputImage.empty() ? app.OutputFolder() / (app.Name() + name) : o.outputImage;
            if (auto c = CaptureTarget(s, s.targets[index], png); !c) return c.GetError();
            summary << "capture: " << png.generic_string() << "\n";
            for (const CaptureRequest& r : frame.Captures())   // the app's own images, in the order it asked
            {
                auto file = CaptureFileFor(app.OutputFolder(), r, png);   // never the target's own file
                if (!file) return file.GetError();
                if (auto c = CaptureImage(*s.device, *s.allocator, *s.pool, r, *file); !c) return c.GetError();
                summary << "capture: " << file->generic_string() << "\n";
            }
        }
        if (s.swapchain)
        {
            const VkSwapchainKHR swapchain = s.swapchain->Handle();
            const VkSemaphore ready = s.readyToPresent[index].Handle();
            const VkPresentInfoKHR present{VK_STRUCTURE_TYPE_PRESENT_INFO_KHR, nullptr, 1u, &ready, 1u, &swapchain, &index, nullptr};
            const VkResult shown = vkQueuePresentKHR(s.device->GraphicsQueue().Handle(), &present);
            if (shown != VK_SUCCESS && shown != VK_SUBOPTIMAL_KHR)
            {
                if (auto done = finish(slot, false); !done) return done.GetError();   // its submit ran: it counts
                return Report(Error{ErrorCode::VulkanCallFailed, "vkQueuePresentKHR", shown});
            }
        }
    }
    for (uint32_t slot = 0u; slot < ring.Slots(); ++slot)  // the frames still running: all have finished before the summary
        if (auto done = finish(slot, false); !done) return done.GetError();
    if (ring.Slots() > 1u)
    {
        summary << "frames in flight: " << ring.Slots() << ", waits: " << ring.WaitSamples() << "\n";
        LogInfo() << kCategory << ring.Slots() << " frames in flight: the CPU waited for a slot " << ring.WaitSamples()
                  << " times, " << ring.MeanWaitNs() / 1000u << " us on average, " << ring.WorstWaitNs() / 1000u << " us at worst" << End();
    }
    return Ok();
}
//@@ end

//@@ step 20
Result<void> AppRunner::CaptureTarget(App::State& s, const TargetImage& target, const std::filesystem::path& file)
{
    const VkImageLayout layout = target.FinalLayout();
    const VkExtent2D e = target.Extent();
    const bool move = layout != VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
    auto ran = ImmediateSubmit(*s.device, *s.pool, [&](VkCommandBuffer cb) {
        if (move)
            TransitionImage(cb, target.Image(), VK_IMAGE_ASPECT_COLOR_BIT, layout, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
        VkBufferImageCopy region{};
        region.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
        region.imageExtent = {e.width, e.height, 1u};
        vkCmdCopyImageToBuffer(cb, target.Image(), VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, s.capture->Handle(), 1u, &region);
        if (move)
            TransitionImage(cb, target.Image(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, layout);
        RecordHostReadBarrier(cb, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
    });
    if (!ran) return ran.GetError();
    if (auto fresh = s.capture->Invalidate(); !fresh) return fresh.GetError();
    std::vector<uint8_t> rgba(size_t{e.width} * e.height * 4u);
    std::memcpy(rgba.data(), s.capture->MappedData(), rgba.size());
    if (target.Format() == VK_FORMAT_B8G8R8A8_UNORM || target.Format() == VK_FORMAT_B8G8R8A8_SRGB)
        for (size_t i = 0; i < rgba.size(); i += 4u)
            std::swap(rgba[i], rgba[i + 2u]);             // a swapchain's B, G, R, A to the PNG's R, G, B, A
    if (!Common::WritePng(file, rgba, e.width, e.height))
        return Report(Error{ErrorCode::FileNotFound, "the capture could not be written to " + file.generic_string()});
    LogInfo() << kCategory << "Captured frame to " << file << End();
    return Ok();
}
//@@ end

//@@ step 21
// Counts the validation layer's errors from every thread. ValidationErrorsOnThisThread sees only the thread that asks,
// and GPU-assisted validation reports from a thread of the layer's own (Lesson 107).
class ValidationErrorSink final : public LogSink
{
public:
    void Write(const LogRecord& record) override
    {
        if (record.category != "Validation" || record.level < LogLevel::Error || record.level == LogLevel::Off)
            return;
        std::lock_guard lock(mutex_);
        ++count_;
    }
    [[nodiscard]] uint64_t Count() const
    {
        std::lock_guard lock(mutex_);
        return count_;
    }
private:
    mutable std::mutex mutex_;
    uint64_t count_{0u};
};

int AppRunner::Run(const std::function<std::unique_ptr<App>()>& make, int argc, const char* const* argv,
                   const std::filesystem::path& appFolder)
{
    // Every line from here on reaches the console, and is kept until the log file can be opened.
    auto console = std::make_shared<ConsoleSink>();
    auto early = std::make_shared<MemorySink>();
    Log::ClearSinks();
    Log::AddSink(console);
    Log::AddSink(early);
    std::unique_ptr<App> app = make();
    app->appFolder_ = appFolder;
    if (const std::optional<int> stop = ParseCommandLine(*app, argc, argv))
    {
        Log::ClearSinks();
        return *stop;
    }
    auto file = OpenOutput(*app, *early);
    if (!file)
    {
        Log::ClearSinks();
        return 1;
    }
    Log::ClearSinks();
    auto validation = std::make_shared<ValidationErrorSink>();
    Log::AddSink(console);
    Log::AddSink(*file);
    Log::AddSink(validation);
    std::string commandLine;
    for (int i = 0; i < argc; ++i)
        commandLine += (i ? " " : "") + std::string(argv[i]);
    LogInfo() << kCategory << app->Name() << ": " << commandLine << End();
    const std::filesystem::path output = app->OutputFolder();
    const std::string name = app->Name();
    std::ostringstream summary;
    summary << "app: " << name << "\ncommand line: " << commandLine << "\n";
    // Setup, the frames, Cleanup (after a failure too, once the device is idle).
    const auto start = std::chrono::steady_clock::now();
    Result<void> result = app->Setup();
    const double setupMs = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
    App::State& s = *app->state_;
    if (result && !s.device)
        result = Report(Error{ErrorCode::InvalidArgument, "Setup returned without calling CreateDevice"});
    if (s.device)
    {
        const VkPhysicalDeviceProperties& p = s.device->Properties();
        summary << "gpu: " << p.deviceName << "\ndriver version: " << p.driverVersion << "\nvulkan: instance "
                << s.instance->NegotiatedVersion().Major() << "." << s.instance->NegotiatedVersion().Minor() << ", device "
                << Version(p.apiVersion) << "\n";
    }
    char ms[32];
    std::snprintf(ms, sizeof ms, "%.1f", setupMs);
    summary << "setup: " << (result ? "ok" : "FAILED") << ", " << ms << " ms\n";
    uint64_t framesRun = 0u;
    if (result)
        result = RunFrames(*app, summary, framesRun);
    if (s.device)
        static_cast<void>(s.device->WaitIdle());
    const Result<void> cleaned = app->Cleanup();
    bool ok = result && cleaned;
    app.reset();                                          // the app's members first, then the device and the instance
    const uint64_t validationErrors = validation->Count();
    if (validationErrors > 0u)
    {
        LogError() << kCategory << "The validation layer reported " << validationErrors << " error(s)" << End();
        ok = false;
    }
    const int code = ok ? 0 : 1;
    summary << "frames run: " << framesRun << "\nvalidation errors: " << validationErrors << "\nresult: "
            << (ok ? "ok" : "FAILED") << "\nexit code: " << code << "\n";
    std::ofstream(output / (name + ".run.txt"), std::ios::trunc) << summary.str();
    LogInfo() << kCategory << "Finished: " << (ok ? "ok" : "FAILED") << ", exit code " << code << End();
    Log::ClearSinks();
    return code;
}

int RunApp(const std::function<std::unique_ptr<App>()>& make, int argc, const char* const* argv,
           const std::filesystem::path& appFolder)
{
    return AppRunner::Run(make, argc, argv, appFolder);
}
//@@ end
} // namespace FRG::Framework
