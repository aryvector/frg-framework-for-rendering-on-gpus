# Lesson 06: the page blocks that are not run, the wrong versions its By-hand answers describe, and what the compiler
# says about the lines the page says it refuses or warns about. Read by frgtools/traces.py 06.
H = 'answer:Core/Flags.hpp'
PD = 'answer:src/Devices/PhysicalDevice.cpp'
FC = 'answer:src/Devices/FeatureChain.cpp'
DV = 'answer:src/Devices/Device.cpp'
FS = 'answer:src/Devices/DeviceFeatureSet.cpp'

NOT_CODE = {
    'uint32_t count = 1;': "Step 1's first-come code: it needs an instance and a GPU, which Lesson 10 makes",
    'auto device = DeviceBuilder()': "Step 6's sketch of a whole device: Build is Lesson 10's",
    'cd frg': 'commands for the terminal',
}

# Each wrong version is one change to one of the answer's files (Flags.hpp, or a .cpp in answer/src/Devices, which
# traces.py links before the reference engine).
VARIANTS = [
    ('contains_any', H, '    return (mask_ & other.mask_) == other.mask_;     // every bit of other is set here',
     '    return (mask_ & other.mask_) != 0;'),
    ('contains_exact', H, '    return (mask_ & other.mask_) == other.mask_;     // every bit of other is set here',
     '    return mask_ == other.mask_;'),
    ('and_ors', H, '    return Flags<EnumT>::FromMask(a.Mask() & b.Mask());', '    return Flags<EnumT>::FromMask(a.Mask() | b.Mask());'),
    ('score_no_isvulkan', PD,
     '    if (!device.apiVersion.IsVulkan())\n    {\n        verdict.rejectReason = "its version is not a Vulkan version (variant " + std::to_string(device.apiVersion.Variant()) + ")";\n        return verdict;\n    }\n',
     ''),
    ('memory_mib', PD, 'static_cast<int>(device.deviceLocalBytes >> 30)', 'static_cast<int>(device.deviceLocalBytes >> 20)'),
    ('select_ge', PD, 'if (!best || verdict.score > bestScore)', 'if (!best || verdict.score >= bestScore)'),
    ('select_no_skip', PD, "        if (!verdict.suitable)\n            continue;                                  // an unsuitable device's score means nothing\n", ''),
    ('select_strict_start', PD, 'if (!best || verdict.score > bestScore)', 'if (verdict.score > bestScore)'),
    ('chain_no_clear', FC, '    node->pNext = nullptr;                // whatever it pointed at before, it now ends the chain\n', ''),
    ('chain_link_before_check', FC,
     '    if (Contains(node->sType))\n        return false;                     // checked before anything is touched\n    node->pNext = nullptr;                // whatever it pointed at before, it now ends the chain\n    if (!nodes_.empty())\n        nodes_.back()->pNext = node;\n',
     '    if (!nodes_.empty())\n        nodes_.back()->pNext = node;\n    if (Contains(node->sType))\n        return false;                     // checked before anything is touched\n    node->pNext = nullptr;                // whatever it pointed at before, it now ends the chain\n'),
    ('chain_reset_no_unlink', FC, '    for (ChainNode* node : nodes_)\n        node->pNext = nullptr;            // unlink first: the nodes outlive the chain\n', ''),
    ('gate11_from_11', FC, 'deviceVersion >= ApiVersion{1u, 2u};   // this structure came with Vulkan 1.2',
     'deviceVersion >= ApiVersion{1u, 1u};'),
    ('gate13_gt', FC, 'deviceVersion >= ApiVersion{1u, 3u};', 'deviceVersion > ApiVersion{1u, 3u};'),
    ('link_forward', FC, '    for (size_t i = structures.size(); i-- > 0;)', '    for (size_t i = 0; i < structures.size(); ++i)'),
    ('append_every_type_repeats', FC,
     '        if (static_cast<const VkBaseInStructure*>(added)->sType == type && !MayRepeatInChain(type))', '        if (false)'),
    ('subgroup_replaced', DV, 'requirements_.requiredSubgroupOps |= ops;', 'requirements_.requiredSubgroupOps = ops;'),
    ('priority_nan', DV, '    if (!(priority >= 0.0f && priority <= 1.0f))     // written this way, a NaN fails the check too',
     '    if (priority < 0.0f || priority > 1.0f)'),
    ('require_leaves_optional', FS, '    std::erase(optionalExtensions_, name);                 // required now: no longer optional\n', ''),
    ('feature_repeat_kept', FS,
     '    for (FeatureRequest& f : features_)\n    {\n        if (f.sType == sType && f.offset == offset)\n        {\n            f.required = f.required || required;           // once, in its first place; required if either asking was\n            return *this;\n        }\n    }\n',
     ''),
    ('feature_later_decides', FS, 'f.required = f.required || required;', 'f.required = required;'),
    ('feature_offset_unchecked', FS, '    if (s == nullptr || FindFeatureMember(*s, offset) == nullptr)\n    {\n        AssertionFailed',
     '    if (s == nullptr)\n    {\n        AssertionFailed'),
    ('structures_per_feature', FS, '        void* structure = out.Find(r.sType);', '        void* structure = nullptr;'),
    ('structures_offset_unchecked', FS, '        if (s == nullptr || FindFeatureMember(*s, r.offset) == nullptr)\n            continue;',
     '        if (s == nullptr)\n            continue;'),
]

COMPILES = [
    # Step 4: a count, or another enum's bits, cannot pass for a set of subgroup operations
    ('count_refused', '#include <Devices/PhysicalDevice.hpp>\nFRG::Devices::SubgroupOps s = 3u;\n', 'error', ''),
    ('other_bits_refused', '#include <Devices/PhysicalDevice.hpp>\nFRG::Devices::SubgroupOps s = VK_SUBGROUP_FEATURE_BALLOT_BIT;\n',
     'error', ''),
    # Step 8: static repeated on a member's definition outside its class template. cl (MSVC 19.51) refuses it once
    # something uses the function, and says nothing while nothing does; with the real Flags.hpp, including
    # Devices/PhysicalDevice.hpp is enough (its bit | bit operator uses FromMask; measured 3 December).
    ('static_repeated_refused', 'template <typename E> struct F { static constexpr F Make(int) noexcept; int m{}; };\n'
     'template <typename E> static constexpr F<E> F<E>::Make(int v) noexcept { F f; f.m = v; return f; }\n'
     'enum class Bit { A = 1 };\nint g() { return F<Bit>::Make(3).m; }\n',
     'error', "error C2724: 'F<Bit>::Make': 'static' should not be used on member functions defined at file scope"),
    # Step 9: a template's parameters are deduced without conversions, so set | bit needs operators of its own
    # (with a bit | bit operator beside it, as Devices/PhysicalDevice.hpp has: cl then says C2678, as it does for the real
    # Flags.hpp with its mixed operators taken out, measured 3 December; with no other operator| in sight it says C2676)
    ('deduction_needs_mixed', 'template <typename E> struct F { constexpr F(E) noexcept {} };\n'
     'template <typename E> F<E> operator|(F<E>, F<E>) noexcept;\nenum class Bit { A = 1, B = 2 };\n'
     'F<Bit> operator|(Bit, Bit) noexcept;\nF<Bit> f(F<Bit> a) { return a | Bit::B; }\n', 'error',
     "error C2678: binary '|': no operator found which takes a left-hand operand of type 'F<Bit>'"),
    ('deduction_note', 'template <typename E> struct F { constexpr F(E) noexcept {} };\n'
     'template <typename E> F<E> operator|(F<E>, F<E>) noexcept;\nenum class Bit { A = 1, B = 2 };\n'
     'F<Bit> operator|(Bit, Bit) noexcept;\nF<Bit> f(F<Bit> a) { return a | Bit::B; }\n', 'error',
     "'F<E> operator |(F<E>,F<E>) noexcept': could not deduce template argument for 'F<E>' from 'Bit'"),
    # Step 14: a size_t is never below 0. cl says nothing at TestEngine's /W3, nor at level 4; its warning C4296 is off
    # unless asked for (here with the pragma that /w14296 stands for).
    ('size_t_never_negative', '#include <cstddef>\nint f(std::size_t n) { int k = 0; for (std::size_t i = n - 1; i >= 0; --i) { if (++k > 3) break; } return k; }\n',
     'ok', ''),
    ('size_t_never_negative_w4', '#pragma warning(push, 4)\n#include <cstddef>\nint f(std::size_t n) { int k = 0; for (std::size_t i = n - 1; i >= 0; --i) { if (++k > 3) break; } return k; }\n',
     'ok', ''),
    ('size_t_never_negative_c4296', '#pragma warning(1: 4296)\n#include <cstddef>\nint f(std::size_t n) { int k = 0; for (std::size_t i = n - 1; i >= 0; --i) { if (++k > 3) break; } return k; }\n',
     'warning', "warning C4296: '>=': expression is always true"),
    # Step 17: arithmetic on a void*: cl refuses it
    ('void_arithmetic_refused', 'void* f(void* p) { return p + 4; }\n', 'error', "error C2036: 'void *': unknown size"),
    # Step 9: a member operator needs its own class on the left
    ('member_needs_class_left', 'enum class Bit { A = 1, B = 2 };\nstruct F { F(Bit) {} F operator|(F) const { return *this; } };\n'
     'F f(F a) { return Bit::B | a; }\n', 'error', "binary '|': 'Bit' does not define this operator"),
    # Step 16: Require of a member of a structure that is not a feature structure does not compile
    ('require_non_feature', '#include <Devices/DeviceFeatureSet.hpp>\nvoid f(FRG::Devices::DeviceFeatureSet& s) '
     '{ s.Require(&VkPhysicalDeviceLimits::timestampComputeAndGraphics); }\n', 'error', 'not a feature structure'),
    # Step 16: a definition without the & matches no declaration
    ('missing_ref_qualifier', '#include <Devices/DeviceFeatureSet.hpp>\nnamespace FRG::Devices {\n'
     'DeviceFeatureSet& DeviceFeatureSet::ComputeOperations() { return *this; }\n}\n', 'error', 'overloaded member function not found'),
    # Step 16: a set cannot be copied
    ('set_not_copied', '#include <Devices/DeviceFeatureSet.hpp>\nvoid f(FRG::Devices::DeviceFeatureSet& a) '
     '{ FRG::Devices::DeviceFeatureSet b = a; (void)b; }\n', 'error', ''),
]
