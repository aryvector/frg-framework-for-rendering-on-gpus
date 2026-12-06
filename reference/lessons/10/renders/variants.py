# Lesson 10: the page blocks that are not run, the wrong versions its By-hand answers describe, and what the compiler
# says about the lines the page says it refuses or warns about. Read by frgtools/traces.py 10.
H = 'answer:Core/Result.hpp'

NOT_CODE = {
    'cd frg': 'commands for the terminal',
}

VARIANTS = [
    # Step 14: ValueOr reads the value without asking first
    ('valueor_no_question', H, '    return HasValue() ? Value() : std::move(fallback);', '    return Value();'),
    # Step 35: MoveInto move-assigns before it asks
    ('moveinto_assign_first', H,
     '    if (!HasValue())\n        return std::move(*this).GetError();       // *this is an lvalue here: std::move picks GetError() &&, a move\n'
     '    destination = std::move(*this).Value();       // move-assigned: a move-only value works, nothing is copied\n',
     '    destination = std::move(*this).Value();\n    if (!HasValue())\n        return std::move(*this).GetError();\n'),
    # Step 18: from_chars's success taken as the whole word
    ('whole_word_unchecked', 'answer:src/Core/Arguments.cpp', '    return error == std::errc{} && end == text.data() + text.size();',
     '    return error == std::errc{} && end != nullptr;'),
    # Step 18: the float's limit compared without std::abs
    ('float_limit_signed', 'answer:src/Core/Arguments.cpp', 'std::abs(value) > std::numeric_limits<float>::max()',
     'value > std::numeric_limits<float>::max()'),
    # Step 20: a suggestion within three edits
    ('suggest_three_edits', 'answer:src/Core/Arguments.cpp', 'size_t nearestDistance = 3;', 'size_t nearestDistance = 4;'),
    # Step 25: validating taken from the request alone
    ('validating_from_request', 'answer:src/Devices/Instance.cpp',
     'const bool validating = desc.enableValidation && Has(extensions.enable, VK_EXT_DEBUG_UTILS_EXTENSION_NAME) &&\n'
     '                            Has(layers.enable, "VK_LAYER_KHRONOS_validation");',
     'const bool validating = desc.enableValidation;'),
    # Step 30: the merge walks to sizeof
    ('merge_to_sizeof', 'answer:src/Devices/Device.cpp',
     '                  offsetof(VkPhysicalDeviceVulkan12Features, subgroupBroadcastDynamicId) + sizeof(VkBool32),\n'
     '                  "Vulkan 1.2',
     '                  sizeof(VkPhysicalDeviceVulkan12Features),\n                  "Vulkan 1.2'),
    # Step 33: the tiling's lists swapped
    ('format_wrong_tiling', 'answer:src/Devices/Device.cpp',
     'tiling == VK_IMAGE_TILING_LINEAR ? supported.linearTilingFeatures\n'
     '                                                                          : supported.optimalTilingFeatures;',
     'tiling == VK_IMAGE_TILING_LINEAR ? supported.optimalTilingFeatures\n'
     '                                                                          : supported.linearTilingFeatures;'),
    # Step 30: a merged field never switched on in Create's structure
    ('merge_not_set', 'answer:src/Devices/Device.cpp', '        target[k] = VK_TRUE;\n', ''),
    # Step 31: a constant priority in place of the description's
    ('priority_constant', 'answer:src/Devices/Device.cpp',
     '    queue.pQueuePriorities = &desc.queuePriority;              // desc lives until Create returns',
     '    static const float one = 1.0f;\n    queue.pQueuePriorities = &one;'),
    # Step 36: the structures not zeroed after their headers
    ('no_zeroing', 'answer:src/Devices/DeviceFeatureSet.cpp',
     '        std::memset(static_cast<std::byte*>(structure) + sizeof(VkBaseOutStructure), 0, s->size - sizeof(VkBaseOutStructure));\n', ''),
    # Step 37: IsEnabled by structure type alone
    ('enabled_by_type', 'answer:src/Devices/DeviceFeatureSet.cpp', 'return f.sType == sType && f.offset == offset;', 'return f.sType == sType;'),
]

MOVE_ONLY = ('struct MoveOnly { MoveOnly() = default; MoveOnly(const MoveOnly&) = delete; MoveOnly(MoveOnly&&) = default; };\n')
COMPILES = [
    # Step 3: a Result-like class with only the & and const & versions of Value(): a move-only value cannot leave a temporary
    ('only_two_versions', '#include <variant>\n' + MOVE_ONLY +
     'template <typename T> struct TwoOnly { std::variant<T, int> s; T& Value() & { return std::get<T>(s); }\n'
     '    const T& Value() const & { return std::get<T>(s); } };\n'
     'TwoOnly<MoveOnly> Make() { return {}; }\nvoid f() { MoveOnly m = Make().Value(); }\n', 'error', 'attempting to reference a deleted function'),
    # Step 12: explicit written again on the definition
    ('explicit_outside', 'struct R { explicit operator bool() const noexcept; };\nexplicit R::operator bool() const noexcept { return true; }\n',
     'error', "cannot be declared with 'explicit' specifier"),
    # Step 13: std::get on the named member cannot be returned as T&&
    ('get_named_member', '#include <variant>\n' + MOVE_ONLY +
     'template <typename T> struct R { std::variant<T, int> s; T&& Value() && { return std::get<T>(s); } };\n'
     'MoveOnly f() { return R<MoveOnly>{}.Value(); }\n', 'error', 'You cannot bind an lvalue to an rvalue reference'),
    # Step 15: a switch with a case forgotten: cl at TestEngine.bat's /W3 says nothing (C4062 needs /w14062: claims.out)
    ('switch_quiet', 'enum class E { A, B };\nconst char* N(E e) { switch (e) { case E::A: return "A"; } return "Unknown"; }\n',
     'ok', ''),
    # Step 15: a default argument written again on the definition
    ('default_repeated', 'struct E { void C(int line = 0); };\nvoid E::C(int line = 0) { (void)line; }\n', 'error',
     'redefinition of default argument'),
    # Step 16: only the & overload: LogError() << error does not compile
    ('temporary_message', '#include <Core/Result.hpp>\nnamespace F { struct M {}; M& operator<<(M& m, int) { return m; } M Make() { return {}; } }\n'
     'void f() { F::Make() << 1; }\n', 'error', 'A non-const reference may only be bound to an lvalue'),
    # Step 17: without a const char* overload, a string literal picks bool over std::string
    ('literal_picks_bool', '#include <string>\n#include <type_traits>\nint Pick(bool);\nchar Pick(std::string);\n'
     'static_assert(std::is_same_v<decltype(Pick("anyone")), int>);\n', 'ok', ''),
    # Step 21: Get of a type it does not support stops at the header's static_assert
    ('get_unsupported', '#include <Core/Arguments.hpp>\n#include <vector>\n'
     'void f(const FRG::Core::ParsedArguments& p) { (void)p.Get<std::vector<int>>("x"); }\n', 'error',
     'Get supports std::string, std::filesystem::path, bool, int'),
    # Step 35: only a bool becomes a Result<void>
    ('only_a_bool', '#include <Core/Result.hpp>\nFRG::Core::Result<void> f(int* p) { return p; }\n', 'error', 'attempting to reference a deleted function'),
]
