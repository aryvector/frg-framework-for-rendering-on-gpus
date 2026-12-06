/**
 * @file    LayerTools.hpp
 * @brief   The validation layer's tools beyond its core checks: synchronization validation, GPU-assisted validation,
 *          debug printf and best practices; which may be asked for together, how to ask for them, and how to read what
 *          each says.
 * @details Design discussion: lessons/109-the-validation-layers-other-tools.html
 *
 *          Each tool sees a kind of mistake the core checks do not (Lesson 109, Steps 2 to 5). They can be asked for in
 *          VkValidationFeaturesEXT, whose extension the layer itself offers (Instance::Create enables it as an
 *          optional extension when the layer is on, Lesson 10); or in the environment variable
 *          VK_KHRONOS_VALIDATION_ENABLES, read by the layer when an instance is made, which needs neither (Lesson 109,
 *          Step 6). When VK_LAYER_ENABLES, the name in the layer's manifest, is set too, the layer reads that one and
 *          not this framework's (Lesson 109,
 *          Step 6; layers 1.3.275 and 1.4.357). With GPU-assisted validation, layer 1.3.275 turns debug printf off
 *          (VUID-VkValidationFeaturesEXT-pEnabledValidationFeatures-02968, in its specification; gone from 1.4.357's),
 *          so a plan leaves printf out (Lesson 109, Step 5).
 *
 *          What a tool says is read from a message's ID, which the layer gives a messenger beside the text: layer
 *          1.4.357 does not write it into the text, as 1.3.275 did, and the Instance's own messenger hands on the text
 *          alone (Lesson 10). A LayerListener hands on both (Lesson 109, Step 9).
 */
#pragma once

#include <Devices/Instance.hpp>
#include <Core/Result.hpp>
#include <Core/UniqueHandle.hpp>

#include <vulkan/vulkan.h>

#include <functional>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace FRG::Debug
{

/// One of the layer's tools.
enum class LayerTool
{
    Synchronization,   ///< hazards between commands: a missing or too narrow barrier (SYNC-HAZARD-...)
    GpuAssisted,       ///< what shaders do on the GPU: a buffer read or written out of range
    DebugPrintf,       ///< what shaders print with debugPrintfEXT
    BestPractices,     ///< what is valid but likely a mistake or slow (...BestPractices-...)
};

/// What to ask the layer for, and what was left out and why.
struct LayerToolPlan final
{
    std::vector<VkValidationFeatureEnableEXT> enables;   ///< in the order of LayerTool, each once
    std::vector<std::string> problems;
};

/// @brief The enables for @p tools, each once, in LayerTool's order. Debug printf with GPU-assisted validation is a
///        problem ending with VUID 02968, and printf is left out: the layer itself left it out (Lesson 109, Step 5).
[[nodiscard]] LayerToolPlan PlanLayerTools(std::span<const LayerTool> tools);

/// @brief The plan's enables as VK_KHRONOS_VALIDATION_ENABLES takes them: their names, joined by commas
///        ("VK_VALIDATION_FEATURE_ENABLE_SYNCHRONIZATION_VALIDATION_EXT,...").
[[nodiscard]] std::string LayerToolEnables(const LayerToolPlan& plan);

/// @brief Sets VK_KHRONOS_VALIDATION_ENABLES to the plan's enables, for the next instance made in this process; an
///        empty plan clears it: _putenv_s with an empty value removes the variable.
/// @return InvalidArgument when the plan has problems; NotSupported when the plan asks for tools and VK_LAYER_ENABLES
///         is set to other ones, since the layer would read that and run them instead. Nothing is set then.
[[nodiscard]] Core::Result<void> RequestLayerTools(const LayerToolPlan& plan);

/// @brief A validation-layer message as a messenger is given it: the severity; the ID, the callback data's
///        pMessageIdName ("SYNC-HAZARD-WRITE-AFTER-WRITE", "VVL-DEBUG-PRINTF"); and the text, its pMessage.
struct LayerMessage final
{
    Devices::MessageSeverity severity{Devices::MessageSeverity::Info};
    std::string     id;     ///< empty when the layer gave none
    std::string     text;
};

/// @brief Called for each message a LayerListener hears, on the thread of the call the layer was in. Must not throw.
using LayerMessageCallback = std::function<void(const LayerMessage&)>;

/**
 * @brief   A messenger of its own on an instance, handing on each message with its ID (Lesson 109, Step 9).
 * @details Made after the instance, so it does not hear what the layer says while the instance is made (its status
 *          message, Lesson 109, Step 6): those reach only the Instance's own messenger. Move-only; the messenger is
 *          destroyed with it, before its instance must be.
 */
class LayerListener final
{
public:
    /// @brief A messenger on @p instance for the messages of @p severities, of the general, validation and
    ///        performance types (not DEVICE_ADDRESS_BINDING), each given to @p callback.
    /// @return InvalidArgument for a null callback or no severity; NotSupported when the instance has no
    ///         VK_EXT_debug_utils (made without validation); the Vulkan error when the messenger is not made.
    [[nodiscard]] static Core::Result<LayerListener> Create(const Devices::Instance& instance, VkDebugUtilsMessageSeverityFlagsEXT severities,
                                                      LayerMessageCallback callback);

    LayerListener(LayerListener&&) noexcept            = default;
    LayerListener& operator=(LayerListener&&) noexcept = default;
    LayerListener(const LayerListener&)                = delete;
    LayerListener& operator=(const LayerListener&)     = delete;
    ~LayerListener()                                   = default;

private:
    LayerListener() = default;

    struct MessengerDeleter final
    {
        VkInstance owner{VK_NULL_HANDLE};
        void operator()(VkDebugUtilsMessengerEXT handle) const noexcept;
    };

    /// The messenger's user data points here. On the heap, so moving the listener does not move what the messenger
    /// points at; declared first, so it is destroyed after the messenger, which the layer may call until it is gone.
    std::unique_ptr<LayerMessageCallback> callback_;
    Core::UniqueHandle<VkDebugUtilsMessengerEXT, MessengerDeleter> messenger_;
};

/// @brief Which tool a message ID comes from, when the ID says: SYNC- synchronization; BestPractices best practices
///        (1.3.275's IDs begin UNASSIGNED-BestPractices-, 1.4.357's BestPractices-); DEBUG-PRINTF printf (a shader's
///        print, WARNING-DEBUG-PRINTF in 1.3.275 and VVL-DEBUG-PRINTF in 1.4.357, and UNASSIGNED-DEBUG-PRINTF, the
///        tool's setup error in 1.3.275). GPU-assisted validation reports what shaders did with the core checks' VUIDs
///        (Lesson 109, Step 3), so those reports give none; its own setup and internal messages
///        (...GPU-Assisted-Validation...) are not read as a tool here. Layer 1.3.275's library also holds the ID
///        "UNASSIGNED-Debug-Printf", in mixed case, which no message measured here carried, and which this does not
///        recognise.
[[nodiscard]] std::optional<LayerTool> ToolOf(std::string_view messageId) noexcept;

/// @brief The words a shader printed, from a message whose ID is a shader's print (WARNING-DEBUG-PRINTF or
///        VVL-DEBUG-PRINTF; empty from any other), in either layout measured: layer 1.4.357's, what follows
///        "DebugPrintf:" and its line break; layer 1.3.275's, what follows the first "| " after "MessageID = ",
///        without the call the layer names first ("vkQueueSubmit(): "). Empty when neither layout is found; another
///        layer may word it otherwise.
[[nodiscard]] std::string PrintfText(const LayerMessage& message);

} // namespace FRG::Debug