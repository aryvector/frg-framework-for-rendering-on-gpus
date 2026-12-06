/**
 * @file    Test109LayerTools.cpp
 * @brief   Lesson 109. Which of the layer's tools may be asked for together, how they are asked for, and what their
 *          messages say: a hazard found by synchronization validation, and a shader's printf read back.
 */
#include "GpuSupport.hpp"
#include "Test109Spirv.hpp"
#include "TestSupport.hpp"
#include <Devices/Device.hpp>
#include <Devices/Instance.hpp>
#include <Debug/LayerTools.hpp>

#include <algorithm>
#include <array>
#include <cstdlib>
#include <mutex>
#include <optional>
#include <span>
#include <string>
#include <vector>

using namespace FRG::Core;
using namespace FRG::Devices;
using namespace FRG::Debug;

TEST_SUITE("L109")
{

namespace
{
// A shader's print as each layer gave it, measured (Lesson 109: renders/make.out, case 7, layer 1.3.275;
// renders/make357.out, case 7, layer 1.4.357).
const LayerMessage k275Printf{MessageSeverity::Info, "WARNING-DEBUG-PRINTF",
                              "Validation Information: [ WARNING-DEBUG-PRINTF ] | MessageID = 0x76589099 | vkQueueSubmit():  "
                              "invocation 2 wrote 14"};
const LayerMessage k357Printf{MessageSeverity::Info, "VVL-DEBUG-PRINTF", "vkQueueSubmit(): pSubmits[0] DebugPrintf:\ninvocation 2 wrote 14"};

/// Whether @p m is the layer's status message listing synchronization validation as on: 1.3.275's "Current Enables:"
/// line, or 1.4.357's list, a tool a line (renders/make.out and renders/make357.out, case 8).
bool ListsSync(const std::string& m)
{
    return m.find("Current Enables: VK_VALIDATION_FEATURE_ENABLE_SYNCHRONIZATION_VALIDATION") != std::string::npos ||
           (m.find("Enabled:\n") != std::string::npos && m.find("- Synchronization\n") != std::string::npos);
}

/// Sets the environment variable @p name to @p value, or removes it when @p value is null.
void SetVariable(const char* name, const char* value)
{
    _putenv_s(name, value ? value : "");   // an empty value removes it
}

/// The messages one instance's layer sent, kept as they came.
struct Heard
{
    std::mutex lock;
    std::vector<std::string> messages;
    bool Any(bool (*is)(const std::string&))
    {
        std::lock_guard<std::mutex> g(lock);
        for (const std::string& m : messages)
            if (is(m)) return true;
        return false;
    }
    /// For a failure's message: how many were heard, and some of them, cut, so a layer that words things otherwise
    /// (a version other than the two Lesson 109 measured, 1.3.275 and 1.4.357) shows what it said. The ones
    /// containing @p word come first; when none does, the first eight, leaving out the loader's notices about other
    /// layers ("Removing layer", "Layer VK_LAYER_..."), which come first on some machines and say nothing about the
    /// tool asked for.
    std::string Sample(const char* word)
    {
        std::lock_guard<std::mutex> g(lock);
        std::string out = std::to_string(messages.size()) + " messages heard";
        std::vector<const std::string*> pick;
        for (const std::string& m : messages)
            if (m.find(word) != std::string::npos && pick.size() < 4u) pick.push_back(&m);
        if (pick.empty())
        {
            out += std::string(", none containing \"") + word + "\"; the first ones:";
            for (const std::string& m : messages)
                if (m.find("Removing layer") == std::string::npos && m.find("Layer VK_LAYER_") == std::string::npos &&
                    pick.size() < 8u)
                    pick.push_back(&m);
        }
        for (const std::string* m : pick) out += "\n  " + m->substr(0, 400);
        return out;
    }
};

/// The tools of @p plan asked for, then an instance whose messages, info and up, go to @p heard, and a device; the
/// variable cleared again at once, so that no later test's instance has the tools.
struct ToolGpu
{
    std::optional<Instance> instance;
    std::optional<Device> device;
    ToolGpu(const LayerToolPlan& plan, Heard& heard)
    {
        const Result<void> asked = RequestLayerTools(plan);
        REQUIRE_MESSAGE(asked, (asked ? "" : asked.GetError().Detail()));
        InstanceBuilder ib;
        ib.SetApplicationName("frg layer tools test").SetValidation(true);
        ib.SetMessageSeverities(VK_DEBUG_UTILS_MESSAGE_SEVERITY_INFO_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT |
                                VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT);
        ib.SetDebugCallback([&heard](MessageSeverity, const char* message) {
            std::lock_guard<std::mutex> g(heard.lock);
            heard.messages.emplace_back(message);
        });
        auto made = ib.Build();
        REQUIRE(RequestLayerTools(LayerToolPlan{}));   // cleared before anything can fail
        REQUIRE_MESSAGE(made, (made ? "" : made.GetError().Detail()));
        instance.emplace(std::move(made).Value());
        DeviceBuilder db;
        db.SetPresentRequired(false);
        auto dev = db.Build(*instance);
        REQUIRE_MESSAGE(dev, (dev ? "" : dev.GetError().Detail()));
        device.emplace(std::move(dev).Value());
    }
    ~ToolGpu()
    {
        device.reset();
        instance.reset();
    }
};

/// A host-visible buffer of 64 bytes for storage and transfers, and its memory.
struct Words
{
    VkDevice d;
    VkBuffer buffer{VK_NULL_HANDLE};
    VkDeviceMemory memory{VK_NULL_HANDLE};
    Words(const Device& device) : d(device.Handle())
    {
        VkBufferCreateInfo bi{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
        bi.size = 64u;
        bi.usage = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT;
        REQUIRE(vkCreateBuffer(d, &bi, nullptr, &buffer) == VK_SUCCESS);
        VkMemoryRequirements r;
        vkGetBufferMemoryRequirements(d, buffer, &r);
        VkPhysicalDeviceMemoryProperties mp;
        vkGetPhysicalDeviceMemoryProperties(device.PhysicalHandle(), &mp);
        uint32_t type = 0u;
        while (type < mp.memoryTypeCount && (!((r.memoryTypeBits >> type) & 1u) ||
                                             !(mp.memoryTypes[type].propertyFlags & VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT))) ++type;
        REQUIRE(type < mp.memoryTypeCount);
        VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
        ai.allocationSize = r.size;
        ai.memoryTypeIndex = type;
        REQUIRE(vkAllocateMemory(d, &ai, nullptr, &memory) == VK_SUCCESS);
        REQUIRE(vkBindBufferMemory(d, buffer, memory, 0u) == VK_SUCCESS);
    }
    ~Words()
    {
        vkDestroyBuffer(d, buffer, nullptr);
        vkFreeMemory(d, memory, nullptr);
    }
};

/// Records with @p record into a command buffer of a pool of its own, submits it to the graphics queue, waits.
template <typename Record>
void Submit(const Device& device, Record record)
{
    const VkDevice d = device.Handle();
    VkCommandPoolCreateInfo pci{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
    pci.queueFamilyIndex = device.GraphicsQueue().FamilyIndex();
    VkCommandPool pool = VK_NULL_HANDLE;
    REQUIRE(vkCreateCommandPool(d, &pci, nullptr, &pool) == VK_SUCCESS);
    VkCommandBufferAllocateInfo ai{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
    ai.commandPool = pool;
    ai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    ai.commandBufferCount = 1u;
    VkCommandBuffer cmd = VK_NULL_HANDLE;
    REQUIRE(vkAllocateCommandBuffers(d, &ai, &cmd) == VK_SUCCESS);
    VkCommandBufferBeginInfo bi{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    REQUIRE(vkBeginCommandBuffer(cmd, &bi) == VK_SUCCESS);
    record(cmd);
    REQUIRE(vkEndCommandBuffer(cmd) == VK_SUCCESS);
    const VkQueue queue = device.GraphicsQueue().Handle();
    VkSubmitInfo si{VK_STRUCTURE_TYPE_SUBMIT_INFO};
    si.commandBufferCount = 1u;
    si.pCommandBuffers = &cmd;
    REQUIRE(vkQueueSubmit(queue, 1u, &si, VK_NULL_HANDLE) == VK_SUCCESS);
    REQUIRE(vkQueueWaitIdle(queue) == VK_SUCCESS);
    vkDestroyCommandPool(d, pool, nullptr);
}
} // namespace

FRG_TEST("Each tool is asked for once, and printf not with GPU-assisted validation",
         "Lesson 109 measured layer 1.3.275 reporting 02968 for printf asked for with GPU-assisted validation, turning "
         "printf off itself, and the process crashing when the shader that prints was then run; layer 1.4.357 ran both.",
         "One enable a tool, in LayerTool's order; printf with GPU-assisted validation left out, as a problem with the VUID.")
{
    const std::array<LayerTool, 3> three{LayerTool::BestPractices, LayerTool::Synchronization, LayerTool::Synchronization};
    const LayerToolPlan a = PlanLayerTools(three);
    REQUIRE(a.enables.size() == 2u);
    CHECK(a.enables[0] == VK_VALIDATION_FEATURE_ENABLE_SYNCHRONIZATION_VALIDATION_EXT);
    CHECK(a.enables[1] == VK_VALIDATION_FEATURE_ENABLE_BEST_PRACTICES_EXT);
    CHECK(a.problems.empty());
    const std::array<LayerTool, 2> clash{LayerTool::DebugPrintf, LayerTool::GpuAssisted};
    const LayerToolPlan b = PlanLayerTools(clash);
    REQUIRE(b.enables.size() == 1u);
    CHECK(b.enables[0] == VK_VALIDATION_FEATURE_ENABLE_GPU_ASSISTED_EXT);
    REQUIRE(b.problems.size() == 1u);
    CHECK(b.problems[0].find("02968") != std::string::npos);
    const std::array<LayerTool, 1> printf{LayerTool::DebugPrintf};
    CHECK(PlanLayerTools(printf).enables == std::vector<VkValidationFeatureEnableEXT>{VK_VALIDATION_FEATURE_ENABLE_DEBUG_PRINTF_EXT});
    CHECK(PlanLayerTools({}).enables.empty());
    const std::array<LayerTool, 1> gpuav{LayerTool::GpuAssisted};
    CHECK(LayerToolEnables(PlanLayerTools(gpuav)) == "VK_VALIDATION_FEATURE_ENABLE_GPU_ASSISTED_EXT");
}

FRG_TEST("The environment variable names the tools, joined by commas",
         "Lesson 109 measured VK_KHRONOS_VALIDATION_ENABLES with two names joined by a comma turning both tools on, "
         "with no VkValidationFeaturesEXT and no extension.",
         "Each enable's name, in the plan's order, joined by commas; nothing for an empty plan; a plan with problems "
         "is refused.")
{
    const std::array<LayerTool, 2> two{LayerTool::Synchronization, LayerTool::BestPractices};
    CHECK(LayerToolEnables(PlanLayerTools(two)) ==
          "VK_VALIDATION_FEATURE_ENABLE_SYNCHRONIZATION_VALIDATION_EXT,VK_VALIDATION_FEATURE_ENABLE_BEST_PRACTICES_EXT");
    CHECK(LayerToolEnables(LayerToolPlan{}).empty());
    const std::array<LayerTool, 2> clash{LayerTool::GpuAssisted, LayerTool::DebugPrintf};
    REQUIRE(RequestLayerTools(LayerToolPlan{}));   // cleared first, so that what follows is this test's own doing
    const Result<void> refused = RequestLayerTools(PlanLayerTools(clash));
    REQUIRE_FALSE(refused);
    CHECK(refused.GetError().Code() == ErrorCode::InvalidArgument);
    CHECK(std::getenv("VK_KHRONOS_VALIDATION_ENABLES") == nullptr);   // a refused plan sets nothing
}

FRG_TEST("Tools asked for while VK_LAYER_ENABLES names others are refused",
         "Lesson 109 measured layers 1.3.275 and 1.4.357 reading VK_LAYER_ENABLES, the name in the manifest, in place of "
         "VK_KHRONOS_VALIDATION_ENABLES when both are set: debug printf asked for under it brought back nothing.",
         "VK_LAYER_ENABLES read first: set and naming other tools, NotSupported, and nothing set.")
{
    const char* before = std::getenv("VK_LAYER_ENABLES");
    const std::string kept = before ? before : "";
    REQUIRE(RequestLayerTools(LayerToolPlan{}));
    SetVariable("VK_LAYER_ENABLES", "VK_VALIDATION_FEATURE_ENABLE_SYNCHRONIZATION_VALIDATION_EXT");
    const std::array<LayerTool, 1> printf{LayerTool::DebugPrintf};
    const Result<void> overridden = RequestLayerTools(PlanLayerTools(printf));
    const bool setAnyway = std::getenv("VK_KHRONOS_VALIDATION_ENABLES") != nullptr;
    const std::array<LayerTool, 1> sync{LayerTool::Synchronization};
    const Result<void> same = RequestLayerTools(PlanLayerTools(sync));   // the very tools VK_LAYER_ENABLES names
    const Result<void> cleared = RequestLayerTools(LayerToolPlan{});      // nothing asked for: nothing to refuse
    SetVariable("VK_LAYER_ENABLES", before ? kept.c_str() : nullptr);
    REQUIRE_FALSE(overridden);
    CHECK(overridden.GetError().Code() == ErrorCode::NotSupported);
    CHECK(overridden.GetError().Detail().find("VK_LAYER_ENABLES") != std::string::npos);
    CHECK_FALSE(setAnyway);
    CHECK(same);
    CHECK(cleared);
    CHECK(std::getenv("VK_KHRONOS_VALIDATION_ENABLES") == nullptr);
}

FRG_TEST("A message's ID says which tool sent it, and a printf message what the shader printed",
         "Lesson 109 measured each tool's IDs on two layers: SYNC-HAZARD-... on both; UNASSIGNED-BestPractices-... "
         "(1.3.275) and BestPractices-... (1.4.357); WARNING-DEBUG-PRINTF and VVL-DEBUG-PRINTF, the shader's words laid "
         "out differently by each; and GPU-assisted validation reporting with a core VUID.",
         "ToolOf: SYNC- at the start, or BestPractices or DEBUG-PRINTF inside. PrintfText: a shader's print only; after "
         "\"DebugPrintf:\" and its line break, or after the MessageID's bar and the call.")
{
    CHECK(ToolOf("SYNC-HAZARD-WRITE-AFTER-WRITE") == LayerTool::Synchronization);
    CHECK(ToolOf("UNASSIGNED-BestPractices-vkAllocateMemory-small-allocation") == LayerTool::BestPractices);
    CHECK(ToolOf("BestPractices-vkBindBufferMemory-small-dedicated-allocation") == LayerTool::BestPractices);
    CHECK(ToolOf("WARNING-DEBUG-PRINTF") == LayerTool::DebugPrintf);
    CHECK(ToolOf("VVL-DEBUG-PRINTF") == LayerTool::DebugPrintf);
    CHECK(ToolOf("UNASSIGNED-DEBUG-PRINTF") == LayerTool::DebugPrintf);
    CHECK_FALSE(ToolOf("VUID-vkCmdDispatch-None-08613").has_value());
    CHECK_FALSE(ToolOf("VUID-vkCmdDispatch-storageBuffers-06936").has_value());
    CHECK_FALSE(ToolOf("CURRENT-VALIDATION-ENABLED").has_value());
    CHECK_FALSE(ToolOf("").has_value());
    CHECK(PrintfText(k275Printf) == "invocation 2 wrote 14");
    CHECK(PrintfText(k357Printf) == "invocation 2 wrote 14");
    const auto print = [](const char* id, const char* text) { return LayerMessage{MessageSeverity::Info, id, text}; };
    CHECK(PrintfText(print("WARNING-DEBUG-PRINTF", "Validation Information: [ WARNING-DEBUG-PRINTF ] | MessageID = 0x1 | vkQueueSubmit():  a | b")) == "a | b");
    CHECK(PrintfText(print("WARNING-DEBUG-PRINTF", "Validation Information: [ WARNING-DEBUG-PRINTF ] | MessageID = 0x1 | f(): g")) == "f(): g");   // a shader's words
    CHECK(PrintfText(print("VVL-DEBUG-PRINTF", "vkQueueSubmit(): pSubmits[0] DebugPrintf:\na | b\nc")) == "a | b\nc");
    CHECK(PrintfText(print("VVL-DEBUG-PRINTF", "no layout known")).empty());
    CHECK(PrintfText(print("SYNC-HAZARD-WRITE-AFTER-WRITE", k357Printf.text.c_str())).empty());   // the ID decides, not the words
    // printf's own setup error, in the form of Lesson 109's case 5 on layer 1.3.275: not a shader's words
    CHECK(PrintfText(print("UNASSIGNED-DEBUG-PRINTF",
                           "Validation Error: [ UNASSIGNED-DEBUG-PRINTF ] | MessageID = 0x1 | vkCreateDevice():  Setup Error.")).empty());
}

FRG_TEST("A listener hears each message with its ID, of the severities asked, until it is gone",
         "Lesson 109: layer 1.4.357 gives a message's ID only beside its text, which the Instance's messenger does not "
         "hand on. Messages injected with vkSubmitDebugUtilsMessageEXT reach every messenger that asks for their "
         "severity and type, the listener's too.",
         "The callback data's pMessageIdName and pMessage into a LayerMessage; the severities asked passed to the "
         "messenger; the callback on the heap, so a move keeps it; the messenger destroyed with the listener.")
{
    FRG_REQUIRE_GPU();
    FRG_REQUIRE_GPU_SUPPORT(FRG::Test::ValidationLayerAvailable(), "the validation layer is not installed");
    InstanceBuilder ib;
    ib.SetApplicationName("frg layer listener test").SetValidation(true).SetDebugCallback([](MessageSeverity, const char*) {});
    auto made = ib.Build();
    REQUIRE_MESSAGE(made, (made ? "" : made.GetError().Detail()));
    const Instance& instance = made.Value();
    const auto submit = reinterpret_cast<PFN_vkSubmitDebugUtilsMessageEXT>(vkGetInstanceProcAddr(instance.Handle(), "vkSubmitDebugUtilsMessageEXT"));
    REQUIRE(submit != nullptr);
    const auto say = [&](VkDebugUtilsMessageSeverityFlagBitsEXT severity, const char* id, const char* text) {
        VkDebugUtilsMessengerCallbackDataEXT data{VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CALLBACK_DATA_EXT};
        data.pMessageIdName = id;
        data.pMessage = text;
        submit(instance.Handle(), severity, VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT, &data);
    };
    std::vector<LayerMessage> got;
    {
        auto made2 = LayerListener::Create(instance, VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT,
                                           [&](const LayerMessage& m) { got.push_back(m); });
        REQUIRE_MESSAGE(made2, (made2 ? "" : made2.GetError().Detail()));
        std::optional<LayerListener> listener(std::move(made2).Value());
        say(VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT, "frg-one", "the first");
        say(VK_DEBUG_UTILS_MESSAGE_SEVERITY_INFO_BIT_EXT, "frg-quiet", "not asked for");
        say(VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT, nullptr, "no ID");
        LayerListener moved(std::move(*listener));
        listener.reset();   // the moved-from one destroyed: it owns nothing now
        say(VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT, "frg-two", "after the move");
    }
    say(VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT, "frg-three", "after the listener is gone");
    REQUIRE(got.size() == 3u);
    CHECK(got[0].severity == MessageSeverity::Warning);
    CHECK(got[0].id == "frg-one");
    CHECK(got[0].text == "the first");
    CHECK(got[1].id.empty());
    CHECK(got[1].text == "no ID");
    CHECK(got[2].id == "frg-two");
    const auto none = LayerListener::Create(instance, VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT, nullptr);
    REQUIRE_FALSE(none);
    CHECK(none.GetError().Code() == ErrorCode::InvalidArgument);
    const auto deaf = LayerListener::Create(instance, 0u, [](const LayerMessage&) {});
    REQUIRE_FALSE(deaf);
    CHECK(deaf.GetError().Code() == ErrorCode::InvalidArgument);
    InstanceBuilder plain;
    plain.SetApplicationName("frg layer listener test, no validation").SetValidation(false);
    auto quiet = plain.Build();
    REQUIRE_MESSAGE(quiet, (quiet ? "" : quiet.GetError().Detail()));
    const auto unheard = LayerListener::Create(quiet.Value(), VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT, [](const LayerMessage&) {});
    REQUIRE_FALSE(unheard);
    CHECK(unheard.GetError().Code() == ErrorCode::NotSupported);
}

FRG_TEST("Synchronization validation asked for in the environment is what the layer turns on",
         "Lesson 109 measured the layer's status message naming the tools it turned on: 1.3.275's \"Current Enables:\" "
         "line, None with nothing asked and VK_VALIDATION_FEATURE_ENABLE_SYNCHRONIZATION_VALIDATION with the variable "
         "set; 1.4.357's list, \"  - Synchronization\" on a line of its own (renders/make.out and make357.out, case 8). The "
         "hazard itself is shown in Step 2, in a process of its own: made here, in the test process, it left layer "
         "1.3.275 crashing in other tests, Lesson 10's (renders/instability.out); layer 1.4.357 did not crash "
         "(renders/instability357.out).",
         "RequestLayerTools before the instance is made; cleared after, so that no other test runs with the tool; "
         "messages from info up, where the status message comes.")
{
    FRG_REQUIRE_GPU();
    FRG_REQUIRE_GPU_SUPPORT(FRG::Test::ValidationLayerAvailable(), "the validation layer is not installed");
    Heard heard;
    const std::array<LayerTool, 1> sync{LayerTool::Synchronization};
    {
        ToolGpu gpu(PlanLayerTools(sync), heard);
    }
    CHECK_MESSAGE(heard.Any(ListsSync), heard.Sample("nable"));
}

FRG_TEST("Debug printf asked for in the environment brings back what the shader printed",
         "Lesson 109 measured four invocations each printing what it wrote: four messages, 0, 7, 14 and 21, on layers "
         "1.3.275 and 1.4.357. Heard here by a LayerListener, which gives each message's ID.",
         "RequestLayerTools with DebugPrintf; a LayerListener for info and up; PrintfText of each message.")
{
    FRG_REQUIRE_GPU();
    FRG_REQUIRE_GPU_SUPPORT(FRG::Test::ValidationLayerAvailable(), "the validation layer is not installed");
    Heard heard;
    std::mutex heardLock;
    std::vector<LayerMessage> messages;   // the listener's, each with its ID
    const std::array<LayerTool, 1> printf{LayerTool::DebugPrintf};
    {
        ToolGpu gpu(PlanLayerTools(printf), heard);
        auto listening = LayerListener::Create(*gpu.instance,
                                               VK_DEBUG_UTILS_MESSAGE_SEVERITY_INFO_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT |
                                                   VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT,
                                               [&](const LayerMessage& m) {
                                                   std::lock_guard<std::mutex> g(heardLock);
                                                   messages.push_back(m);
                                               });
        REQUIRE_MESSAGE(listening, (listening ? "" : listening.GetError().Detail()));
        const VkDevice d = gpu.device->Handle();
        Words words(*gpu.device);
        VkDescriptorSetLayoutBinding b{0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1u, VK_SHADER_STAGE_COMPUTE_BIT, nullptr};
        VkDescriptorSetLayoutCreateInfo dl{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
        dl.bindingCount = 1u;
        dl.pBindings = &b;
        VkDescriptorSetLayout setLayout = VK_NULL_HANDLE;
        REQUIRE(vkCreateDescriptorSetLayout(d, &dl, nullptr, &setLayout) == VK_SUCCESS);
        VkPipelineLayoutCreateInfo pli{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
        pli.setLayoutCount = 1u;
        pli.pSetLayouts = &setLayout;
        VkPipelineLayout layout = VK_NULL_HANDLE;
        REQUIRE(vkCreatePipelineLayout(d, &pli, nullptr, &layout) == VK_SUCCESS);
        VkShaderModuleCreateInfo sm{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
        sm.codeSize = sizeof test109::k_prints_comp;
        sm.pCode = test109::k_prints_comp;
        VkShaderModule module = VK_NULL_HANDLE;
        REQUIRE(vkCreateShaderModule(d, &sm, nullptr, &module) == VK_SUCCESS);
        VkComputePipelineCreateInfo cp{VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO};
        cp.stage = {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0u, VK_SHADER_STAGE_COMPUTE_BIT, module, "main", nullptr};
        cp.layout = layout;
        VkPipeline pipeline = VK_NULL_HANDLE;
        REQUIRE(vkCreateComputePipelines(d, VK_NULL_HANDLE, 1u, &cp, nullptr, &pipeline) == VK_SUCCESS);
        VkDescriptorPoolSize ps{VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1u};
        VkDescriptorPoolCreateInfo dpi{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};
        dpi.maxSets = 1u;
        dpi.poolSizeCount = 1u;
        dpi.pPoolSizes = &ps;
        VkDescriptorPool dpool = VK_NULL_HANDLE;
        REQUIRE(vkCreateDescriptorPool(d, &dpi, nullptr, &dpool) == VK_SUCCESS);
        VkDescriptorSetAllocateInfo dsa{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
        dsa.descriptorPool = dpool;
        dsa.descriptorSetCount = 1u;
        dsa.pSetLayouts = &setLayout;
        VkDescriptorSet set = VK_NULL_HANDLE;
        REQUIRE(vkAllocateDescriptorSets(d, &dsa, &set) == VK_SUCCESS);
        const VkDescriptorBufferInfo info{words.buffer, 0u, VK_WHOLE_SIZE};
        VkWriteDescriptorSet w{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
        w.dstSet = set;
        w.descriptorCount = 1u;
        w.descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
        w.pBufferInfo = &info;
        vkUpdateDescriptorSets(d, 1u, &w, 0u, nullptr);
        Submit(*gpu.device, [&](VkCommandBuffer cmd) {
            vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline);
            vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, layout, 0u, 1u, &set, 0u, nullptr);
            vkCmdDispatch(cmd, 1u, 1u, 1u);
        });
        vkDestroyDescriptorPool(d, dpool, nullptr);
        vkDestroyPipeline(d, pipeline, nullptr);
        vkDestroyShaderModule(d, module, nullptr);
        vkDestroyPipelineLayout(d, layout, nullptr);
        vkDestroyDescriptorSetLayout(d, setLayout, nullptr);
    }
    std::vector<std::string> printed;
    std::string ids;   // for a failure's message: every ID the listener heard
    for (const LayerMessage& m : messages)
    {
        ids += (ids.empty() ? "" : ", ") + (m.id.empty() ? std::string("(none)") : m.id);
        if (ToolOf(m.id) == LayerTool::DebugPrintf && !PrintfText(m).empty()) printed.push_back(PrintfText(m));
    }
    REQUIRE_MESSAGE(printed.size() == 4u, "printf messages read: " << printed.size() << "; IDs heard: " << ids << "; " << heard.Sample("rintf"));
    std::sort(printed.begin(), printed.end());
    CHECK(printed[0] == "invocation 0 wrote 0");
    CHECK(printed[1] == "invocation 1 wrote 7");
    CHECK(printed[2] == "invocation 2 wrote 14");
    CHECK(printed[3] == "invocation 3 wrote 21");
}

} // TEST_SUITE
