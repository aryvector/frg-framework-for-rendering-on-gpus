// Lesson 109's traces, each with a check for every state its comments claim (maintainer/tools/traces.py 109 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. Wrong versions: renders/variants.py, each one
// change to the lesson's answer file (answer/src/Debug/LayerTools.cpp), which is linked first, so the answer's
// definitions are what runs.
// Step 8 needs no GPU: it reads and sets environment variables of this process. Step 9's listener runs on this
// machine's lavapipe (llvmpipe (LLVM 21.1.7, 256 bits)) with validation layer 1.4.357, through the engine's own
// Instance; its messages are handed to the layer with vkSubmitDebugUtilsMessageEXT, as the tests' are.
#include <Debug/LayerTools.hpp>
#include <Devices/Instance.hpp>
#include <vulkan/vulkan.h>
#include "trace_support.hpp"

#include <array>
#include <cstdio>
#include <cstdlib>
#include <optional>
#include <string>
#include <vector>

using namespace FRG::Core;
using namespace FRG::Devices;
using namespace FRG::Debug;

namespace
{
[[noreturn]] void Stop(const char* what, const std::string& detail)
{
    std::printf("%s: %s\n", what, detail.c_str());
    std::exit(2);
}

// One instance with validation, the engine's own messenger on it. Never destroyed: the process ends after the traces.
const Instance& G()
{
    static Instance* g = [] {
        auto made = InstanceBuilder().SetApplicationName("lesson 109 traces").SetValidation(true).Build();
        if (!made) Stop("no instance", made.GetError().Detail());
        return new Instance(std::move(made).Value());
    }();
    return *g;
}

// A message of one's own, handed to the layer: it reaches every messenger that asks for its severity and type.
void Say(const Instance& instance, VkDebugUtilsMessageSeverityFlagBitsEXT severity, VkDebugUtilsMessageTypeFlagsEXT type,
         const char* id, const char* text)
{
    const auto submit = reinterpret_cast<PFN_vkSubmitDebugUtilsMessageEXT>(
        vkGetInstanceProcAddr(instance.Handle(), "vkSubmitDebugUtilsMessageEXT"));
    if (!submit) Stop("no vkSubmitDebugUtilsMessageEXT", "");
    VkDebugUtilsMessengerCallbackDataEXT data{VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CALLBACK_DATA_EXT};
    data.pMessageIdName = id;
    data.pMessage = text;
    submit(instance.Handle(), severity, type, &data);
}

using Enables = std::vector<VkValidationFeatureEnableEXT>;
constexpr auto kSync = VK_VALIDATION_FEATURE_ENABLE_SYNCHRONIZATION_VALIDATION_EXT;
constexpr auto kGpu = VK_VALIDATION_FEATURE_ENABLE_GPU_ASSISTED_EXT;
constexpr auto kPrintf = VK_VALIDATION_FEATURE_ENABLE_DEBUG_PRINTF_EXT;
constexpr auto kBest = VK_VALIDATION_FEATURE_ENABLE_BEST_PRACTICES_EXT;
const std::string kSyncName = "VK_VALIDATION_FEATURE_ENABLE_SYNCHRONIZATION_VALIDATION_EXT";
const char* const kVar = "VK_KHRONOS_VALIDATION_ENABLES";
bool Is(const char* name, const std::string& value)
{
    const char* v = std::getenv(name);
    return v != nullptr && value == v;
}
} // namespace

TRACE(step8)
{
    _putenv_s("VK_LAYER_ENABLES", "");   //~
    const std::array<LayerTool, 3> asked{LayerTool::BestPractices, LayerTool::Synchronization, LayerTool::Synchronization};
    LayerToolPlan plan = PlanLayerTools(asked);
    // plan.enables: VK_VALIDATION_FEATURE_ENABLE_SYNCHRONIZATION_VALIDATION_EXT, then
    //               VK_VALIDATION_FEATURE_ENABLE_BEST_PRACTICES_EXT: each tool once, in LayerTool's order
    CHECK((plan.enables == Enables{kSync, kBest}));
    WRONG("best_first", (plan.enables == Enables{kBest, kSync}));
    std::string text = LayerToolEnables(plan);
    // text: "VK_VALIDATION_FEATURE_ENABLE_SYNCHRONIZATION_VALIDATION_EXT,VK_VALIDATION_FEATURE_ENABLE_BEST_PRACTICES_EXT"
    CHECK(text == "VK_VALIDATION_FEATURE_ENABLE_SYNCHRONIZATION_VALIDATION_EXT,VK_VALIDATION_FEATURE_ENABLE_BEST_PRACTICES_EXT");
    Result<void> set = RequestLayerTools(plan);
    // set: success; VK_KHRONOS_VALIDATION_ENABLES holds text, for the next instance made in this process
    CHECK(set && Is(kVar, text));
    Result<void> cleared = RequestLayerTools(LayerToolPlan{});
    // cleared: success; the variable is gone: std::getenv gives null for it
    CHECK(cleared && std::getenv(kVar) == nullptr);
    WRONG("empty_leaves", Is(kVar, text));
    _putenv_s(kVar, "");   //~
}

// Step 8: the further cases, By hand, and the reminder.
TRACE(byhand_step8)
{
    _putenv_s("VK_LAYER_ENABLES", "");
    _putenv_s(kVar, "");
    // further cases
    const std::array<LayerTool, 2> both{LayerTool::DebugPrintf, LayerTool::GpuAssisted};
    CHECK((PlanLayerTools(both).enables == Enables{kGpu, kPrintf}));
    const std::array<LayerTool, 1> printf{LayerTool::DebugPrintf};
    CHECK((PlanLayerTools(printf).enables == Enables{kPrintf}));
    CHECK(PlanLayerTools({}).enables.empty() && LayerToolEnables(LayerToolPlan{}).empty());
    // By hand: GPU-assisted alone
    const std::array<LayerTool, 1> gpuav{LayerTool::GpuAssisted};
    CHECK(LayerToolEnables(PlanLayerTools(gpuav)) == "VK_VALIDATION_FEATURE_ENABLE_GPU_ASSISTED_EXT");
    // under VK_LAYER_ENABLES naming synchronization validation
    _putenv_s("VK_LAYER_ENABLES", kSyncName.c_str());
    const Result<void> refused = RequestLayerTools(PlanLayerTools(printf));
    const bool setAnyway = std::getenv(kVar) != nullptr;
    CHECK(!refused && refused.GetError().Code() == ErrorCode::NotSupported);
    CHECK(!refused && refused.GetError().Detail() == "VK_LAYER_ENABLES is set to " + kSyncName +
                                                         ", which the layer reads in place of VK_KHRONOS_VALIDATION_ENABLES: "
                                                         "the tools asked for would not run");
    CHECK(!setAnyway);
    const std::array<LayerTool, 1> sync{LayerTool::Synchronization};
    const Result<void> same = RequestLayerTools(PlanLayerTools(sync));
    CHECK(same && Is(kVar, kSyncName));
    const Result<void> empty = RequestLayerTools(LayerToolPlan{});
    CHECK(empty && std::getenv(kVar) == nullptr);
    _putenv_s("VK_LAYER_ENABLES", "");
    // By hand: a version that puts best practices first gives both tests of the plan a different order
    const std::array<LayerTool, 3> asked{LayerTool::BestPractices, LayerTool::Synchronization, LayerTool::Synchronization};
    WRONG("best_first", (PlanLayerTools(asked).enables == Enables{kBest, kSync}) &&
                            LayerToolEnables(PlanLayerTools(asked)) ==
                                "VK_VALIDATION_FEATURE_ENABLE_BEST_PRACTICES_EXT," + kSyncName);
    // the reminder: _putenv_s with an empty value removes; std::getenv gives null for a variable not set
    _putenv_s("FRG_TRACE_109", "x");
    CHECK(Is("FRG_TRACE_109", "x"));
    _putenv_s("FRG_TRACE_109", "");
    CHECK(std::getenv("FRG_TRACE_109") == nullptr);
}

TRACE(step9)
{
    const Instance& instance = G();   //~
    auto say = [&](VkDebugUtilsMessageSeverityFlagBitsEXT severity, const char* id, const char* text) {   //~
        Say(instance, severity, VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT, id, text);   //~
    };   //~
    std::vector<LayerMessage> heard;
    auto made = LayerListener::Create(instance, VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT,
                                      [&](const LayerMessage& m) { heard.push_back(m); });
    // made: a listener, a messenger of its own on instance, for warnings
    CHECK(made);
    say(VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT, "frg-one", "the first");
    // heard: 1 message: severity Warning, id "frg-one", text "the first"
    CHECK(heard.size() == 1u && heard[0].severity == MessageSeverity::Warning && heard[0].id == "frg-one" &&
          heard[0].text == "the first");
    say(VK_DEBUG_UTILS_MESSAGE_SEVERITY_INFO_BIT_EXT, "frg-quiet", "not asked for");
    // heard: still 1: info was not asked for
    CHECK(heard.size() == 1u);
}

TRACE(step9_read)
{
    std::optional<LayerTool> a = ToolOf("SYNC-HAZARD-WRITE-AFTER-WRITE");             // a: Synchronization
    CHECK(a == LayerTool::Synchronization);
    std::optional<LayerTool> b = ToolOf("VUID-vkCmdDispatch-storageBuffers-06936");   // b: empty: a VUID names no tool
    CHECK(!b.has_value());
    LayerMessage print{MessageSeverity::Info, "VVL-DEBUG-PRINTF",
                       "vkQueueSubmit(): pSubmits[0] DebugPrintf:\ninvocation 2 wrote 14"};   // Step 6's print
    std::string words = PrintfText(print);   // words: "invocation 2 wrote 14"
    CHECK(words == "invocation 2 wrote 14");
    WRONG("line_break_kept", words == "\ninvocation 2 wrote 14");
}

// Step 9: the further cases and By hand.
TRACE(byhand_step9)
{
    const Instance& instance = G();
    constexpr auto W = VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT;
    constexpr auto GENERAL = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT;
    std::vector<LayerMessage> got;
    {
        auto made = LayerListener::Create(instance, W, [&](const LayerMessage& m) { got.push_back(m); });
        if (!made) Stop("no listener", made.GetError().Detail());
        std::optional<LayerListener> listener(std::move(made).Value());
        Say(instance, W, GENERAL, nullptr, "no ID");
        LayerListener moved(std::move(*listener));
        listener.reset();   // the one moved from, destroyed
        Say(instance, W, GENERAL, "frg-two", "after the move");
        Say(instance, W, VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT, "frg-v", "of the validation type");
    }
    Say(instance, W, GENERAL, "frg-three", "after the listener is gone");
    CHECK(got.size() == 3u && got[0].id.empty() && got[0].text == "no ID" && got[1].id == "frg-two" &&
          got[2].id == "frg-v");
    // By hand: a version that asks for the general type only does not hear the validation-type message
    WRONG("general_only", got.size() == 2u && got[1].id == "frg-two");
    // refusals
    const auto none = LayerListener::Create(instance, W, nullptr);
    CHECK(!none && none.GetError().Code() == ErrorCode::InvalidArgument);
    const auto deaf = LayerListener::Create(instance, 0u, [](const LayerMessage&) {});
    CHECK(!deaf && deaf.GetError().Code() == ErrorCode::InvalidArgument);
    auto plain = InstanceBuilder().SetApplicationName("lesson 109 traces, no validation").SetValidation(false).Build();
    if (!plain) Stop("no instance without validation", plain.GetError().Detail());
    const auto unheard = LayerListener::Create(plain.Value(), W, [](const LayerMessage&) {});
    CHECK(!unheard && unheard.GetError().Code() == ErrorCode::NotSupported &&
          unheard.GetError().Detail() == "the instance has no VK_EXT_debug_utils: it was made without validation");
    // ToolOf
    CHECK(ToolOf("BestPractices-vkBindBufferMemory-small-dedicated-allocation") == LayerTool::BestPractices);
    CHECK(ToolOf("VVL-DEBUG-PRINTF") == LayerTool::DebugPrintf);
    CHECK(!ToolOf("CURRENT-VALIDATION-ENABLED").has_value() && !ToolOf("").has_value());
    // PrintfText
    const auto print = [](const char* id, const char* text) { return LayerMessage{MessageSeverity::Info, id, text}; };
    CHECK(PrintfText(print("VVL-DEBUG-PRINTF", "vkQueueSubmit(): pSubmits[0] DebugPrintf:\na | b\nc")) == "a | b\nc");
    CHECK(PrintfText(print("VVL-DEBUG-PRINTF", "no layout known")).empty());
    CHECK(PrintfText(print("SYNC-HAZARD-WRITE-AFTER-WRITE",
                           "vkQueueSubmit(): pSubmits[0] DebugPrintf:\ninvocation 2 wrote 14")).empty());
    // By hand: two printed lines, and a version that starts after the last line break
    const std::string two = PrintfText(print("VVL-DEBUG-PRINTF", "vkQueueSubmit(): pSubmits[0] DebugPrintf:\nlight 7\nof 9"));
    CHECK(two == "light 7\nof 9");
    WRONG("last_line_break", two == "of 9" &&
                                 PrintfText(print("VVL-DEBUG-PRINTF", "vkQueueSubmit(): pSubmits[0] DebugPrintf:\na | b\nc")) == "c");
    // the arithmetic of 13: "DebugPrintf:" is 12 characters, and the line break one more
    CHECK(std::string("DebugPrintf:").size() == 12u && std::string("DebugPrintf:\n").size() == 13u);
}
