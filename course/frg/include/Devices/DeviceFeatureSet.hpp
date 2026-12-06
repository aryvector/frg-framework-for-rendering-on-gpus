/**
 * @file    DeviceFeatureSet.hpp
 * @brief   What an app needs of a GPU, said once: the queues, the extensions, and any feature of any feature structure.
 * @details Design discussion: lessons/06-device-and-features.html (asking), lessons/10-error-handling.html (checking
 *          a GPU, and enabling).
 *
 *              DeviceFeatureSet features;
 *              features.GraphicsOperations()
 *                      .RequireExtension(VK_EXT_MESH_SHADER_EXTENSION_NAME)
 *                      .Require(&VkPhysicalDeviceMeshShaderFeaturesEXT::meshShader)
 *                      .Require(&VkPhysicalDeviceFeatures::samplerAnisotropy)
 *                      .Optional(&VkPhysicalDeviceVulkan12Features::shaderFloat16);
 *
 *          A feature is named by its member: `&Structure::member`. The structure's type tells which VkStructureType
 *          it is (kFeatureSType, in FeatureStructs.hpp), and the member where in it the VkBool32 is. Vulkan 1.0's
 *          features, VkPhysicalDeviceFeatures, have no structure type of their own: they travel inside
 *          VkPhysicalDeviceFeatures2, and their offsets are counted from its start.
 *
 *          Lesson 06 writes the asking and the structures; Lesson 10, with a GPU to ask, Missing and ApplyTo.
 */
#pragma once

#include <Core/Result.hpp>
#include <Devices/FeatureStructs.hpp>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <span>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

#include <vulkan/vulkan_core.h>

namespace FRG::Devices
{

class DeviceBuilder;

/// One feature asked for: which structure, which of its VkBool32 members, and whether the GPU must have it.
struct FeatureRequest final
{
    VkStructureType sType{VK_STRUCTURE_TYPE_MAX_ENUM};
    size_t          offset{0u};   ///< of the member, from the structure's start (Vulkan 1.0's: VkPhysicalDeviceFeatures2's)
    bool            required{true};
};

/**
 * @brief   Feature structures, made for a device: each zero but for its sType and the members set to VK_TRUE.
 * @details Owns them. DeviceBuilder::AddExtensionStruct keeps only the pointers, so this must outlive the Build that
 *          reads them.
 */
class FeatureStructures final
{
public:
    /// @brief  The structure of type @p sType, or nullptr if there is none.
    [[nodiscard]] void* Find(VkStructureType sType) const noexcept;
    /// @brief  Every structure, in the order they were made: what to give AddExtensionStruct, one by one.
    [[nodiscard]] std::vector<void*> Pointers() const;
    [[nodiscard]] size_t Count() const noexcept { return structures_.size(); }

private:
    friend class DeviceFeatureSet;
    struct Owned final
    {
        VkStructureType              sType;
        std::unique_ptr<std::byte[]> bytes;   ///< new[] aligns for any structure Vulkan has
    };
    std::vector<Owned> structures_;
};

/**
 * @brief   Everything an app needs of a GPU: queue abilities, extensions, features. Asked for once; checked against
 *          a GPU (Missing); then turned into what a DeviceBuilder takes (ApplyTo).
 */
class DeviceFeatureSet final
{
public:
    // Every asking function but AddFeature comes twice. On a named set (`features.ComputeOperations()`) it returns the
    // set itself; on a set made in the same line (`DeviceFeatureSet{}.ComputeOperations()`) it returns the set to move
    // from, so `CreateDevice(DeviceFeatureSet{}.ComputeOperations())` works. Use that one-line form only as an argument
    // or to make a set by value, never to bind a reference: the set it names ends with the line. A set cannot be copied
    // (it owns its structures): a named one goes to CreateDevice with std::move. The && forms are given; they call the
    // & ones.

    /// @brief  A queue family that can draw. On by default: most apps draw.
    DeviceFeatureSet& GraphicsOperations() &;
    DeviceFeatureSet&& GraphicsOperations() && { return std::move(GraphicsOperations()); }
    /// @brief  A queue family that can also dispatch compute work.
    DeviceFeatureSet& ComputeOperations() &;
    DeviceFeatureSet&& ComputeOperations() && { return std::move(ComputeOperations()); }

    /**
     * @brief   Lesson 59: a compute queue of its own, of a family other than the graphics one, where the GPU has one;
     *          and ComputeOperations() as well. Given: it sets two switches.
     * @par What must hold
     * Never missing: a GPU without such a family is not rejected, and its device has one queue, which
     * Device::ComputeQueue then gives. It asks for compute too, so that this one queue, the graphics family's, can take
     * the compute work. ApplyTo passes the wish to the builder (DeviceBuilder::SetAsyncCompute).
     */
    DeviceFeatureSet& AsyncCompute() & noexcept
    {
        asyncCompute_ = true;
        compute_ = true;
        return *this;
    }
    DeviceFeatureSet&& AsyncCompute() && noexcept { return std::move(AsyncCompute()); }

    /// @brief  Requires the six Vulkan 1.2 features a BindlessTable needs (Lesson 42): runtimeDescriptorArray,
    ///         descriptorBindingPartiallyBound, descriptorBindingSampledImageUpdateAfterBind,
    ///         descriptorBindingUpdateUnusedWhilePending, descriptorBindingVariableDescriptorCount and
    ///         shaderSampledImageArrayNonUniformIndexing. Not VkPhysicalDeviceVulkan12Features::descriptorIndexing,
    ///         which says a GPU has the minimum set and, enabled, turns none of them on.
    DeviceFeatureSet& DescriptorIndexing() &;
    DeviceFeatureSet&& DescriptorIndexing() && { return std::move(DescriptorIndexing()); }

    /**
     * @brief   A device extension the GPU must have, enabled on the device. Asking twice keeps one.
     * @par What must hold
     * An extension asked for as optional and then as required is required (and listed once, among the required).
     */
    DeviceFeatureSet& RequireExtension(std::string name) &;
    DeviceFeatureSet&& RequireExtension(std::string name) && { return std::move(RequireExtension(std::move(name))); }
    /// @brief  A device extension enabled if the GPU has it. Ignored if it is already required.
    DeviceFeatureSet& OptionalExtension(std::string name) &;
    DeviceFeatureSet&& OptionalExtension(std::string name) && { return std::move(OptionalExtension(std::move(name))); }

    /**
     * @brief   A feature the GPU must have: `Require(&VkPhysicalDeviceMeshShaderFeaturesEXT::meshShader)`.
     * @details @p S must be a feature structure (one of FeatureStructs.hpp's), or VkPhysicalDeviceFeatures: anything
     *          else does not compile.
     */
    template <class S>
    DeviceFeatureSet& Require(VkBool32 S::* member) &
    {
        return AddFeature(kFeatureSType<S>, OffsetOf(member), true);
    }
    template <class S>
    DeviceFeatureSet&& Require(VkBool32 S::* member) && { return std::move(Require(member)); }

    /// @brief  A feature enabled if the GPU has it: IsEnabled says, after ApplyTo.
    template <class S>
    DeviceFeatureSet& Optional(VkBool32 S::* member) &
    {
        return AddFeature(kFeatureSType<S>, OffsetOf(member), false);
    }
    template <class S>
    DeviceFeatureSet&& Optional(VkBool32 S::* member) && { return std::move(Optional(member)); }

    /**
     * @brief   Adds one feature, by structure type and offset: what Require and Optional call.
     * @par What must hold
     * A feature asked for twice is kept once, in its first place; required if either asking was. An sType that is
     * not in kFeatureStructs, or an offset that is not one of its members', is a bug: AssertionFailed("a feature member",
     * ...), and nothing is added.
     */
    DeviceFeatureSet& AddFeature(VkStructureType sType, size_t offset, bool required);

    [[nodiscard]] bool NeedsGraphics() const noexcept { return graphics_; }
    [[nodiscard]] bool NeedsCompute() const noexcept { return compute_; }
    /**
     * @brief   Lesson 59: whether AsyncCompute was asked for.
     * @par What must hold
     * False until AsyncCompute is called; true from then on.
     */
    [[nodiscard]] bool WantsAsyncCompute() const noexcept { return asyncCompute_; }
    [[nodiscard]] const std::vector<std::string>&    RequiredExtensions() const noexcept { return requiredExtensions_; }
    [[nodiscard]] const std::vector<std::string>&    OptionalExtensions() const noexcept { return optionalExtensions_; }
    [[nodiscard]] const std::vector<FeatureRequest>& Features() const noexcept { return features_; }

    /**
     * @brief   A feature's name, for a person: "samplerAnisotropy (Vulkan 1.0)",
     *          "shaderFloat16 (Vulkan 1.2)", "meshShader (VK_EXT_mesh_shader)".
     * @par What must hold
     * The member's name from kFeatureStructs, then, in brackets, "Vulkan " and the version for core Vulkan's
     * structures, or the extension's name. An unknown structure or offset gives "unknown feature".
     */
    [[nodiscard]] static std::string NameOf(const FeatureRequest& request);

    /**
     * @brief   The structures that enable @p features: one per structure type, in the order each type first appears,
     *          each zero but for its sType and those members set to VK_TRUE, each pNext null.
     */
    [[nodiscard]] static FeatureStructures MakeStructures(std::span<const FeatureRequest> features);

    /**
     * @brief   What @p gpu lacks of what is required, one line each, in the order asked: "extension
     *          VK_EXT_mesh_shader", then "feature meshShader (VK_EXT_mesh_shader)". Empty: it has everything.
     * @details Asks the GPU with vkGetPhysicalDeviceFeatures2, chaining one zeroed structure of every type asked
     *          for, except a type the GPU cannot know: one whose extension it lacks, or whose Vulkan version is above
     *          the GPU's. Those features are missing without asking (and asking would break a rule: such a
     *          structure must not be chained).
     *          Optional extensions and features are never missing. Queue abilities are not checked here: device
     *          selection checks them (Lesson 06's ScoreDevice).
     */
    [[nodiscard]] std::vector<std::string> Missing(VkPhysicalDevice gpu) const;

    /**
     * @brief   Fills @p builder for @p gpu: the GPU itself, the queue abilities, the wish for a compute queue of its
     *          own (AsyncCompute: DeviceBuilder::SetAsyncCompute, added in Lesson 59), the required extensions, those of
     *          the optional ones the GPU has, and the structures that enable every required feature and every
     *          optional one the GPU has. Fails, logged once (category Device), with FeatureUnsupported and Missing's
     *          lines, if the GPU lacks anything required.
     * @warning The structures are kept in this set: it must outlive @p builder's Build.
     */
    [[nodiscard]] Core::Result<void> ApplyTo(DeviceBuilder& builder, VkPhysicalDevice gpu);

    /// @brief  After ApplyTo: whether @p member is enabled (required, or optional and the GPU had it).
    template <class S>
    [[nodiscard]] bool IsEnabled(VkBool32 S::* member) const
    {
        return IsEnabled(kFeatureSType<S>, OffsetOf(member));
    }
    [[nodiscard]] bool IsEnabled(VkStructureType sType, size_t offset) const noexcept;
    /// @brief  After ApplyTo: whether extension @p name is enabled.
    [[nodiscard]] bool IsExtensionEnabled(std::string_view name) const noexcept;

private:
    template <class S>
    static size_t OffsetOf(VkBool32 S::* member)
    {
        static_assert(kFeatureSType<S> != VK_STRUCTURE_TYPE_MAX_ENUM,
                      "not a feature structure: Require and Optional take a member of VkPhysicalDeviceFeatures or of "
                      "a structure that extends VkPhysicalDeviceFeatures2");
        const S probe{};
        const size_t offset = static_cast<size_t>(reinterpret_cast<const std::byte*>(&(probe.*member)) -
                                                  reinterpret_cast<const std::byte*>(&probe));
        if constexpr (std::is_same_v<S, VkPhysicalDeviceFeatures>)
            return offsetof(VkPhysicalDeviceFeatures2, features) + offset;
        else
            return offset;
    }

    bool                        graphics_{true};
    bool                        compute_{false};
    bool                        asyncCompute_{false};
    std::vector<std::string>    requiredExtensions_;
    std::vector<std::string>    optionalExtensions_;
    std::vector<FeatureRequest> features_;
    // What ApplyTo enabled, and the structures it made: they must live as long as the builder reads them.
    std::vector<FeatureRequest> enabled_;
    std::vector<std::string>    enabledExtensions_;
    FeatureStructures           structures_;
};

} // namespace FRG::Devices
