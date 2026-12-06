/**
 * @file    App.hpp
 * @brief   The app: what every program built on FRG derives from. It says what it needs and what it does each frame;
 *          the framework does the rest: the command line, the log file, the GPU, the device, the window or the
 *          offscreen target, the frame loop, the captures, and the run's summary.
 * @details Design discussion: lessons/37-frame-pacing.html
 *
 *          An app is three files. main.cpp is one line, `return FRG::Framework::Run<Apps::Triangle>(argc, argv);`
 *          (Run.hpp). Triangle.hpp declares the class, in namespace Apps; Triangle.cpp writes its three functions:
 *
 *              class Triangle final : public FRG::Framework::App
 *              {
 *              public:
 *                  Triangle() : App("Triangle", "One triangle, three colours")
 *                  {
 *                      AddOption("spin", "Degrees the triangle turns each frame", spin_);   // --spin 5
 *                  }
 *                  FRG::Core::Result<void> Setup() override;                         // make what every frame uses
 *                  FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;   // record, submit
 *                  FRG::Core::Result<void> Cleanup() override;                       // optional
 *              private:
 *                  float spin_{0.f};
 *              };
 *
 *          The rule the framework keeps: it takes the ceremony, never the topic. It makes the device and the targets
 *          and runs the loop; what an app draws, dispatches, queries or traces, and every barrier's stages and
 *          accesses, stay in the app.
 */
#pragma once

#include <Commands/Command.hpp>
#include <Common/Std.hpp>
#include <Core/Arguments.hpp>
#include <Core/Result.hpp>
#include <Devices/Device.hpp>
#include <Devices/DeviceFeatureSet.hpp>
#include <Devices/DeviceFunctions.hpp>
#include <Devices/Instance.hpp>
#include <FrameGraph/RenderPass.hpp>
#include <GpuMemory/MemoryAllocator.hpp>
#include <Presentation/Swapchain.hpp>
#include <Resources/Buffer.hpp>
#include <Resources/Image.hpp>
#include <Sync/Sync.hpp>

#include <cstdint>
#include <filesystem>
#include <functional>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

#include <vulkan/vulkan.h>

struct GLFWwindow;   // GLFW's window, when the framework is built with it (FRG_HAS_GLFW)

namespace FRG::Framework
{

/// A choice option's names and the value each stands for, in the order --help lists them.
template <class T>
using ChoiceTable = std::vector<std::pair<std::string, T>>;

/// The options every app has (lessons/37, "The standard options"). Run fills them before Setup.
struct StandardOptions final
{
    uint32_t              frames{1u};              ///< --frames: ExecuteIteration runs this many times
    std::filesystem::path outputFolder;            ///< --output_folder: the log, the run summary and the captures
    std::filesystem::path outputImage;             ///< --output_image: the capture, written exactly here
    int64_t               captureFrame{-1};        ///< --capture_frame: which frame is captured; -1, the last
    uint32_t              width{512u};             ///< --width
    uint32_t              height{512u};            ///< --height
    bool                  window{false};           ///< --window: a window, a surface and a swapchain
    bool                  headlessSurface{false};  ///< --headless_surface: the window path, on VK_EXT_headless_surface
    std::string           gpu;                     ///< --gpu: part of a GPU's name (case ignored), or its index
    bool                  listGpus{false};         ///< --list_gpus: print every GPU, then stop
    bool                  validation{true};        ///< --validation: the validation layer
    bool                  syncValidation{true};    ///< --sync_validation: its synchronization checks
};

/// One image a frame may draw into: the offscreen image, or one of the swapchain's.
class TargetImage final
{
public:
    [[nodiscard]] VkImage       Image() const noexcept { return image_; }
    [[nodiscard]] VkImageView   View() const noexcept { return view_; }
    [[nodiscard]] VkFormat      Format() const noexcept { return format_; }
    [[nodiscard]] VkExtent2D    Extent() const noexcept { return extent_; }
    [[nodiscard]] VkRect2D      Area() const noexcept { return {{0, 0}, extent_}; }
    [[nodiscard]] uint32_t      Index() const noexcept { return index_; }
    /// @brief  Where a frame must leave it: PRESENT_SRC_KHR with a window, TRANSFER_SRC_OPTIMAL without.
    [[nodiscard]] VkImageLayout FinalLayout() const noexcept { return finalLayout_; }
    /// @brief  What the image was made for: `(Usage() & VK_IMAGE_USAGE_STORAGE_BIT) != 0` says whether a compute
    ///         shader may write it as a storage image (the offscreen target can; a swapchain's images cannot).
    [[nodiscard]] VkImageUsageFlags Usage() const noexcept { return usage_; }

    TargetImage() = default;
    TargetImage(VkImage image, VkImageView view, VkFormat format, VkExtent2D extent, uint32_t index,
                VkImageLayout finalLayout, VkImageUsageFlags usage) noexcept
        : image_{image}, view_{view}, format_{format}, extent_{extent}, index_{index}, finalLayout_{finalLayout},
          usage_{usage} {}

private:
    VkImage       image_{VK_NULL_HANDLE};
    VkImageView   view_{VK_NULL_HANDLE};
    VkFormat      format_{VK_FORMAT_UNDEFINED};
    VkExtent2D    extent_{};
    uint32_t      index_{0u};
    VkImageLayout finalLayout_{VK_IMAGE_LAYOUT_UNDEFINED};
    VkImageUsageFlags usage_{0u};
};

/// One image an app asked to have written after its frame (Frame::Capture): mip level 0, array layer 0. The framework
/// writes it with Framework/Capture.hpp's CaptureImage.
struct CaptureRequest final
{
    VkImage       image{VK_NULL_HANDLE};
    VkFormat      format{VK_FORMAT_UNDEFINED};
    VkExtent2D    extent{};
    VkImageLayout layout{VK_IMAGE_LAYOUT_UNDEFINED};   ///< where the frame left it; the capture puts it back there
    std::string   name;                              ///< the file is <output folder>/<name>.png
    VkImageUsageFlags     usage{0u};                 ///< the image's Usage(): a capture needs TRANSFER_SRC
    VkSampleCountFlagBits samples{VK_SAMPLE_COUNT_1_BIT};   ///< the image's Samples(): a capture needs 1
};

/// @brief  @p text with A to Z made a to z: names compared as Windows compares file names, by default.
[[nodiscard]] inline std::string CaptureLowerCase(std::string text)
{
    for (char& c : text)
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    return text;
}

/**
 * @brief   Why @p name cannot name a capture's file, <name>.png in the output folder; empty when it can. Given.
 * @details Refused, so that a name fails at once, when it is asked for rather than when its file is written after the
 *          frame, and never writes outside the output folder:
 *          an empty name, "." or ".."; a folder separator or a drive ('/', '\', ':'); the other characters Windows
 *          forbids in a file name (< > " | ? *) and the control characters 1 to 31; and Windows's device names CON, PRN,
 *          AUX, NUL, CONIN$, CONOUT$, COM1 to 9 and LPT1 to 9, in any case, alone, before a dot or spaces ("nul.d", "con ").
 */
[[nodiscard]] inline std::string CaptureNameProblem(const std::string& name)
{
    if (name.empty() || name == "." || name == "..")
        return "the name is empty, \".\" or \"..\"";
    for (const char c : name)
        if (c == '/' || c == '\\' || c == ':')
            return "the name is a file's, without a folder or a drive: no '/', '\\' or ':'";
        else if (c == '<' || c == '>' || c == '"' || c == '|' || c == '?' || c == '*' || (c > 0 && c < 32))
            return "Windows forbids < > \" | ? * and the control characters in a file name";
    std::string stem = CaptureLowerCase(name.substr(0, name.find('.'))); stem.erase(stem.find_last_not_of(' ') + 1u);
    for (const char* reserved : {"con", "prn", "aux", "nul", "conin$", "conout$"})
        if (stem == reserved) return "\"" + stem + "\" is a device name on Windows, not a file";
    if (stem.size() == 4u && (stem.rfind("com", 0) == 0 || stem.rfind("lpt", 0) == 0) && stem[3] >= '1' && stem[3] <= '9')
        return "\"" + stem + "\" is a device name on Windows, not a file";
    return {};
}

/**
 * @brief   One frame: its command buffer, its target, and the ways its work is ordered.
 * @details A frame usually clears the target first. Common::Colours (Common/Colour.hpp) names colours to clear to,
 *          Plum among them, a dark background; Colour::AsClearColor gives the VkClearColorValue.
 *          A Vulkan structure written with designated initialisers, `VkRenderingInfo{.sType = ..., .layerCount = 1u}`,
 *          leaves every member not named zero, which is what Vulkan wants.
 *          The target's contents are not kept between frames: each frame starts with it in UNDEFINED and must leave
 *          it in Target().FinalLayout(). ExecuteIteration records into CommandBuffer() (reset, not begun) and gives it
 *          to Submit, once. The framework then captures the target if this frame is the captured one (waiting for its
 *          fence first), then each image the frame asked for with Capture, and, with a window, presents it.
 *
 *          Frames in flight (App::SetFramesInFlight, Lesson 37): frame N uses slot Slot() = N % SlotCount(), with that
 *          slot's command buffer, fence and, without a window, its own target. Before frame N starts, the framework
 *          waits for the fence of frame N - SlotCount(), the last frame that used the slot; with one slot, the frame
 *          before. Data an app changes every frame is kept once per slot and indexed by Slot(): a slot's copy is free
 *          again when the frame starts, while the other slots' frames may still be running. So is an image every
 *          frame writes (a depth image, say): one per slot, or ordered after the last frame's use (Lesson 37, Step 3).
 */
class Frame final
{
public:
    [[nodiscard]] uint64_t           Index() const noexcept { return index_; }
    /// @brief  The slot this frame uses, Index() % SlotCount(): which copy of per-frame data it may write.
    [[nodiscard]] uint32_t           Slot() const noexcept { return slot_; }
    /// @brief  How many slots there are: the app's FramesInFlight(), 1 unless it asked for more.
    [[nodiscard]] uint32_t           SlotCount() const noexcept { return slots_; }
    [[nodiscard]] VkCommandBuffer    CommandBuffer() const noexcept { return commandBuffer_; }
    [[nodiscard]] const TargetImage& Target() const noexcept { return *target_; }
    /// @brief  With a window: signalled when the target may be written. Submit waits on it. Without: null.
    [[nodiscard]] VkSemaphore AcquiredSemaphore() const noexcept { return acquired_; }
    /// @brief  With a window: Submit signals it, and presenting waits on it. Without: null.
    [[nodiscard]] VkSemaphore ReadyToPresentSemaphore() const noexcept { return readyToPresent_; }
    /// @brief  Submit signals it; the framework waits on it before this slot is used again (the next frame, with one).
    [[nodiscard]] VkFence     Fence() const noexcept { return fence_; }
    /// @brief  Whether this is the frame the framework captures (--capture_frame; the last, by default).
    [[nodiscard]] bool        IsCaptured() const noexcept { return captured_; }

    /**
     * @brief   Asks for @p image to be written to <OutputFolder()>/<@p name>.png after this frame, beside the target's
     *          capture: a shadow map, a multisampled image's resolve target, a compute shader's output. @p layout is
     *          the layout this frame leaves the image in; the capture moves it to TRANSFER_SRC_OPTIMAL and back.
     * @details Only the captured frame's requests are kept (IsCaptured()): on any other frame this does nothing, so an
     *          app may ask every frame. After that frame's fence the framework writes each image in the order asked
     *          (Framework/Capture.hpp's CaptureImage: mip level 0, layer 0; its formats, and how depth becomes grey),
     *          and adds a line "capture: <file>" to the run summary for each. The run fails, with InvalidArgument and
     *          nothing recorded, for an image without TRANSFER_SRC usage or with more than one sample (capture a
     *          multisampled image's resolve target), and for a name whose file is the target's own capture; with
     *          NotSupported for a format the capture does not read.
     * @par What must hold
     * @p name is a file name without its extension that CaptureNameProblem accepts; and no two requests of a frame
     * share a name, in any case ("Depth" and "depth" are one file on Windows). Anything else, or a null image,
     * is a bug (AssertionFailed: by default the program stops; under a handler that returns, the request is not kept).
     * Given: it checks and stores.
     */
    void Capture(const Resources::Image& image, VkImageLayout layout, std::string name)
    {
        if (!captured_) return;
        if (const std::string problem = CaptureNameProblem(name); !problem.empty())
            return Core::AssertionFailed("a name CaptureNameProblem accepts", "Frame::Capture(\"" + name + "\"): " + problem);
        for (const CaptureRequest& r : captures_)
            if (CaptureLowerCase(r.name) == CaptureLowerCase(name))
                return Core::AssertionFailed("one request per name", "Frame::Capture(\"" + name + "\") in frame " +
                                             std::to_string(index_) + ": \"" + r.name + "\" was asked for already, and "
                                             "the second would overwrite the first");
        if (image.Handle() == VK_NULL_HANDLE)
            return Core::AssertionFailed("an image", "Frame::Capture(\"" + name + "\"): the image is null");
        captures_.push_back({image.Handle(), image.Format(), image.Extent(), layout, std::move(name), image.Usage(),
                             image.Samples()});
    }
    /// @brief  The requests Capture kept, in the order asked: what the framework writes after this frame.
    [[nodiscard]] const std::vector<CaptureRequest>& Captures() const noexcept { return captures_; }

    /// @brief  Records a viewport and a scissor covering the whole target (vkCmdSetViewport, vkCmdSetScissor).
    void SetViewportAndScissor(VkCommandBuffer commandBuffer) const;

    /**
     * @brief   Submits @p commandBuffer (ended) to the graphics queue: waiting on AcquiredSemaphore (with a window) at
     *          every stage, signalling ReadyToPresentSemaphore (with a window) and the Fence.
     * @par What must hold
     * Once per frame: a second Submit is refused (InvalidArgument: "Frame::Submit called twice in frame N: a frame
     * submits once") and submits nothing; none is reported by ExecuteIteration's caller (InvalidArgument:
     * "ExecuteIteration must Submit exactly once; frame N submitted 0 times"). A failed submit comes back as the
     * queue's error; ValidationFailed means it reached the queue all the same, and it is not counted.
     */
    [[nodiscard]] Core::Result<void> Submit(VkCommandBuffer commandBuffer);

    [[nodiscard]] uint32_t SubmitCount() const noexcept { return submits_; }

    Frame(uint64_t index, VkCommandBuffer commandBuffer, const TargetImage& target, VkSemaphore acquired,
          VkSemaphore readyToPresent, VkFence fence, VkQueue queue, uint32_t slot = 0u, uint32_t slots = 1u,
          bool captured = false) noexcept
        : index_{index}, commandBuffer_{commandBuffer}, target_{&target}, acquired_{acquired},
          readyToPresent_{readyToPresent}, fence_{fence}, queue_{queue}, slot_{slot}, slots_{slots}, captured_{captured} {}

private:
    uint64_t           index_{0u};
    VkCommandBuffer    commandBuffer_{VK_NULL_HANDLE};
    const TargetImage* target_{nullptr};
    VkSemaphore        acquired_{VK_NULL_HANDLE};
    VkSemaphore        readyToPresent_{VK_NULL_HANDLE};
    VkFence            fence_{VK_NULL_HANDLE};
    VkQueue            queue_{VK_NULL_HANDLE};
    uint32_t           slot_{0u};
    uint32_t           slots_{1u};
    uint32_t           submits_{0u};
    bool               captured_{false};
    std::vector<CaptureRequest> captures_;
};

/// How an option of the app's is declared to the parser, and read back into its variable. AddOption makes one.
struct OptionBinding final
{
    std::string                                               name;
    std::function<void(Core::Arguments&)>                     declare;
    std::function<void(const Core::ParsedArguments&)>         read;
};

class App
{
public:
    /// @brief  @p name is the app's: the log's category, the log file's and the captures' names. @p brief: --help's line.
    App(std::string name, std::string brief);
    /// Defined here, not in App.cpp: then every file that uses App has its table of virtual functions, and a test build
    /// of a learner who has not yet written App.cpp still links and lists what is missing.
    virtual ~App() = default;
    App(const App&) = delete;
    App& operator=(const App&) = delete;

    /// Makes what every frame uses. Called once, after the command line is parsed; it calls CreateDevice.
    [[nodiscard]] virtual Core::Result<void> Setup() = 0;
    /// Records and submits one frame. Called --frames times.
    [[nodiscard]] virtual Core::Result<void> ExecuteIteration(Frame& frame) = 0;
    /// Releases what Setup made, if the app wants to before its members are destroyed. Called after the frames, and
    /// after a failure too, once the device is idle.
    [[nodiscard]] virtual Core::Result<void> Cleanup() { return Core::Ok(); }

    [[nodiscard]] const std::string& Name() const noexcept { return name_; }
    [[nodiscard]] const std::string& Brief() const noexcept { return brief_; }
    /// The app's log category, its name: `LogInfo() << LogCategory() << ...` in a member function says which app wrote it.
    [[nodiscard]] Core::LogCategoryName LogCategory() const noexcept { return {name_}; }
    /// Another category, named on the spot: `LogCategory("Upload")`, as in any engine class.
    [[nodiscard]] static constexpr Core::LogCategoryName LogCategory(std::string_view other) noexcept { return {other}; }
    [[nodiscard]] const std::vector<OptionBinding>& Options() const noexcept { return options_; }
    /// @brief  How many frames may be in flight at once: 1 unless the app called SetFramesInFlight.
    [[nodiscard]] uint32_t FramesInFlight() const noexcept { return framesInFlight_; }

    /// The most frames in flight an app may ask for. Lesson 37 measured what a third slot buys over two (little);
    /// a fourth is allowed, more is taken as a mistake.
    static constexpr uint32_t kMaxFramesInFlight = 4u;

protected:
    /**
     * @brief   Lets up to @p frames frames be in flight: the CPU records frame N while the GPU still runs frames
     *          N - 1 down to N - frames + 1 (Lesson 37). Call it before CreateDevice: in the constructor, or in Setup.
     * @details CreateDevice then makes one command buffer, one fence and one acquire semaphore per slot, and, without
     *          a window, one offscreen target per slot (TargetImages() has @p frames of them). An app that changes
     *          data every frame (a uniform buffer, a descriptor set it rewrites) keeps one copy per slot and uses
     *          frame.Slot()'s; and an image every frame writes (a depth image, say): one per slot, or ordered after
     *          the last frame's use (Lesson 37, Step 3). Left uncalled, 1: each frame waits for the one before.
     * @par What must hold
     * @p frames from 1 to kMaxFramesInFlight, before CreateDevice. Anything else is a bug (AssertionFailed: by default
     * the program stops; under a handler that returns, nothing changes). Given: it checks and stores.
     */
    void SetFramesInFlight(uint32_t frames)
    {
        if (frames == 0u || frames > kMaxFramesInFlight)
            Core::AssertionFailed("1 <= frames <= kMaxFramesInFlight", "SetFramesInFlight(" + std::to_string(frames) +
                                  "): an app has 1 to " + std::to_string(kMaxFramesInFlight) + " frames in flight");
        else if (state_->device)
            Core::AssertionFailed("before CreateDevice", "SetFramesInFlight after CreateDevice: the slots are made");
        else
            framesInFlight_ = frames;
    }

    /**
     * @brief   An option of the app's: `--name value`, written into @p variable before Setup; its value now is the
     *          default. bool is a flag (`--name`, `--no-name`); int, uint32_t, int64_t, uint64_t, float, double,
     *          std::string and std::filesystem::path take a value. Call it in the constructor.
     */
    template <class T>
    void AddOption(std::string name, std::string help, T& variable)
    {
        static_assert(std::is_same_v<T, bool> || std::is_same_v<T, int> || std::is_same_v<T, uint32_t> ||
                      std::is_same_v<T, int64_t> || std::is_same_v<T, uint64_t> || std::is_same_v<T, float> ||
                      std::is_same_v<T, double> || std::is_same_v<T, std::string> ||
                      std::is_same_v<T, std::filesystem::path>,
                      "AddOption takes bool, int, uint32_t, int64_t, uint64_t, float, double, std::string or a path");
        T* target = &variable;
        OptionBinding b;
        b.name = name;
        if constexpr (std::is_same_v<T, bool>)
            b.declare = [name, help, target](Core::Arguments& a) { a.AddFlag(name, help, *target); };
        else
            b.declare = [name, help, target](Core::Arguments& a) { a.AddOption(name, help, *target); };
        b.read = [name, target](const Core::ParsedArguments& p) { *target = p.Get<T>(name); };
        options_.push_back(std::move(b));
    }

    /**
     * @brief   An option that is one of @p choices, by name: `--mistake stage`. Its value is written into @p variable
     *          before Setup; @p defaultChoice must be one of the names. A name not in the table stops the run before
     *          Setup: the parser's message, and exit code 2. --help lists the names in the table's order.
     */
    template <class T>
    void AddChoiceOption(std::string name, std::string help, const ChoiceTable<T>& choices, T& variable,
                         std::string defaultChoice)
    {
        T* target = &variable;
        std::vector<std::string> names;
        for (const auto& [n, v] : choices) names.push_back(n);
        OptionBinding b;
        b.name = name;
        b.declare = [name, help, names, defaultChoice](Core::Arguments& a) { a.AddChoice(name, help, names, defaultChoice); };
        b.read = [name, choices, target](const Core::ParsedArguments& p) {
            const std::string chosen = p.Get<std::string>(name);
            for (const auto& [n, v] : choices)
                if (n == chosen) *target = v;
        };
        options_.push_back(std::move(b));
    }

    /**
     * @brief   Makes the instance (validation as the options say), chooses the GPU (--gpu, or the best that has
     *          everything @p features requires), makes the device from @p features (ApplyTo), the memory allocator,
     *          a command pool, each slot's frame resources (FramesInFlight()), and the targets: the swapchain's images
     *          with --window (or --headless_surface), else one offscreen image per slot of --width x --height,
     *          R8G8B8A8_UNORM, usable as a colour
     *          attachment, a storage image, a sampled image, and a transfer source and destination. A swapchain's
     *          images are a colour attachment and a transfer source and destination, not a storage image: an app that
     *          writes the target from a compute shader asks TargetImage::Usage() first.
     * @details Call it once, from Setup. Until it has succeeded, Device() and the targets do not exist: calling them
     *          is a bug (AssertionFailed). A failure is logged where it is found and comes back.
     */
    [[nodiscard]] Core::Result<void> CreateDevice(Devices::DeviceFeatureSet features);

    [[nodiscard]] const Devices::Instance&          Instance() const;
    [[nodiscard]] const Devices::Device&            Device() const;
    [[nodiscard]] GpuMemory::MemoryAllocator&       Allocator();
    /// @brief  A command pool of the graphics family, for work outside the frames (ImmediateSubmit in Setup).
    [[nodiscard]] Commands::CommandPool&            SetupPool();
    [[nodiscard]] const Devices::DeviceFunctions&   Functions() const;
    /// @brief  What CreateDevice was given, after ApplyTo: IsEnabled says which optional features the device has.
    [[nodiscard]] const Devices::DeviceFeatureSet&  Features() const;
    [[nodiscard]] std::span<const TargetImage>      TargetImages() const;
    [[nodiscard]] VkFormat   TargetFormat() const;
    [[nodiscard]] VkExtent2D TargetExtent() const;
    [[nodiscard]] uint32_t   TargetWidth() const;
    [[nodiscard]] uint32_t   TargetHeight() const;
    [[nodiscard]] VkViewport TargetViewport() const;   ///< the whole target, depth 0 to 1
    [[nodiscard]] VkRect2D   TargetScissor() const;    ///< the whole target

    /**
     * @brief   One framebuffer of @p pass for each target image, in TargetImages' order: the target's view is
     *          attachment 0, then @p others (a depth image's view, say), all the target's size (Lesson 67).
     * @details Frame k draws into TargetImages()[frame.Target().Index()]: begin the render pass on that framebuffer.
     *          The window cannot be resized, so the targets, and these, live as long as the app.
     */
    [[nodiscard]] Core::Result<std::vector<FrameGraph::Framebuffer>> MakeTargetFramebuffers(
        const FrameGraph::RenderPass& pass, std::span<const VkImageView> others = {}) const;
    /// @brief  @p relative inside the app's Source folder: ShaderPath("Shaders/triangle.vert").
    [[nodiscard]] std::filesystem::path ShaderPath(std::string_view relative) const;
    [[nodiscard]] std::filesystem::path OutputFolder() const;
    [[nodiscard]] const StandardOptions& Standard() const noexcept { return standard_; }

private:
    friend class AppRunner;     // Run.cpp: parses the options into these, and drives the frames

    /// Everything CreateDevice makes, in the order it makes it; each Make function is one step of CreateDevice. The
    /// destructor waits for the device, then destroys them in the reverse order.
    struct State final
    {
        std::optional<Devices::Instance>        instance;
        Devices::DeviceFeatureSet               features;
        GLFWwindow*                             window{nullptr};        ///< with --window
        std::optional<Presentation::Surface>    surface;                ///< with --window or --headless_surface
        VkPhysicalDevice                        gpu{VK_NULL_HANDLE};
        std::optional<Devices::Device>          device;
        Devices::DeviceFunctions                functions{};
        std::optional<GpuMemory::MemoryAllocator> allocator;
        std::optional<Commands::CommandPool>    pool;                   ///< the app's, for work outside the frames
        std::optional<Commands::CommandPool>    framePool;              ///< the frames' command buffers'
        std::vector<VkCommandBuffer>            frameCommands;          ///< one per slot
        std::vector<Sync::Fence>                fences;                 ///< one per slot: signalled by the slot's frame
        std::optional<Presentation::Swapchain>  swapchain;              ///< with a surface
        std::vector<Sync::Semaphore>            acquired;               ///< one per slot, with a surface
        std::vector<Sync::Semaphore>            readyToPresent;         ///< one per swapchain image, not per frame
        std::vector<Resources::Image>           offscreen;              ///< one per slot, without a surface
        std::vector<TargetImage>                targets;
        std::optional<Resources::Buffer>        capture;                ///< host-visible: the captured frame's texels

        [[nodiscard]] Core::Result<void> MakeInstance(const App& app);
        [[nodiscard]] Core::Result<void> MakeSurface(const App& app);
        [[nodiscard]] Core::Result<void> ChooseGpu(const App& app);
        [[nodiscard]] Core::Result<void> MakeDevice(const App& app);
        [[nodiscard]] Core::Result<void> MakeFrameResources(const App& app);
        [[nodiscard]] Core::Result<void> MakeTargets(const App& app);
        ~State();
    };

    std::string                name_;
    std::string                brief_;
    std::vector<OptionBinding> options_;
    StandardOptions            standard_;
    uint32_t                   framesInFlight_{1u};
    std::filesystem::path      appFolder_;   ///< Apps/NNx: Source/ and Output/ are inside it
    std::unique_ptr<State>     state_;
};

} // namespace FRG::Framework
