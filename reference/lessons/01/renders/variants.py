# Lesson 01: the page blocks that are not run, the wrong versions its By-hand answers describe, and what the compiler
# says about the lines the page says it refuses or warns about. Read by frgtools/traces.py 01.
H = 'answer:Core/UniqueHandle.hpp'

NOT_CODE = {
    'template <typename HandleT, typename DeleterT>': "Step 4's shape of a definition, with placeholders",
    'cd frg': 'commands for the terminal',
}

# Each wrong version is one change to the answer's header; the texts are mutations.py's for the same mistake.
VARIANTS = [
    ('destructor_no_check', H, '~UniqueHandle() noexcept\n{\n    if (handle_ != HandleT{})\n        deleter_(handle_);',
     '~UniqueHandle() noexcept\n{\n    deleter_(handle_);'),
    ('release_emptied_first', H, '    HandleT released = handle_;\n    handle_ = HandleT{};',
     '    handle_ = HandleT{};\n    HandleT released = handle_;'),
    ('move_source_kept', H, '    : handle_{other.handle_}, deleter_{std::move(other.deleter_)}\n{\n    other.handle_ = HandleT{};\n}',
     '    : handle_{other.handle_}, deleter_{std::move(other.deleter_)}\n{\n}'),
    ('move_deleter_not_taken', H, '    : handle_{other.handle_}, deleter_{std::move(other.deleter_)}', '    : handle_{other.handle_}, deleter_{}'),
    ('assign_destroys_adopted', H,
     '        if (handle_ != HandleT{})\n            deleter_(handle_);\n        handle_       = other.handle_;\n',
     '        handle_       = other.handle_;\n        if (handle_ != HandleT{})\n            deleter_(handle_);\n'),
    ('assign_no_self_check', H, '    if (this != &other)\n    {\n        if (handle_', '    {\n        if (handle_'),
    ('reset_no_same_check', H, '    if (handle == handle_)\n        return;\n', ''),
    ('swap_handles_only', H, '    std::swap(deleter_, other.deleter_);\n', ''),
]

PRELUDE = '#include <Core/UniqueHandle.hpp>\nstruct D { void operator()(int) const noexcept {} };\nusing Handle = FRG::Core::UniqueHandle<int, D>;\n'
COMPILES = [
    # Step 7: `h.Release();` on its own line
    ('release_dropped_warns', PRELUDE + 'void f() { Handle h{13, D{}}; h.Release(); }\n', 'warning',
     'warning C4858: discarding return value: ownership is transferred; dropping this leaks the handle'),
    # Step 6 and Going deeper: with explicit, if (handle) compiles; handle + 1 and a == b do not
    ('bool_in_if_compiles', PRELUDE + 'void f() { Handle h{1, D{}}; if (h) { } }\n', 'ok', ''),
    ('bool_plus_one_refused', PRELUDE + 'int f() { Handle h{1, D{}}; return h + 1; }\n', 'error', ''),
    ('bool_compare_refused', PRELUDE + 'bool f() { Handle a{1, D{}}, b{2, D{}}; return a == b; }\n', 'error', ''),
    # Step 4's Deeper box: explicit repeated on the definition (MSVC 19.51's words)
    ('explicit_repeated_refused', '#include <Core/UniqueHandle.hpp>\ntemplate <typename T> struct W { explicit W(T); };\n'
     'template <typename T> explicit W<T>::W(T) {}\n', 'error', "cannot be declared with 'explicit' specifier"),
    # Step 3: copying one wrapper into another does not compile
    ('copy_refused', PRELUDE + 'void f() { Handle a{1, D{}}; Handle b = a; }\n', 'error', 'attempting to reference a deleted function'),
    # Going deeper, std::unique_ptr: in a 32-bit build VkBuffer and VkImage are 64-bit integers. vulkan_core.h sets
    # VK_USE_64_BIT_PTR_DEFINES to 0 for any target that is not 64-bit (lines 29-35); no 32-bit build was run.
    ('handles_32bit', '#define VK_USE_64_BIT_PTR_DEFINES 0\n#include <vulkan/vulkan.h>\n#include <cstdint>\n#include <type_traits>\n'
     'static_assert(std::is_same_v<VkBuffer, uint64_t> && std::is_same_v<VkImage, uint64_t>);\n', 'ok', ''),
    # Going deeper: the sizes measured on MSVC 19.51's library (compilers.out, "Going deeper: sizes")
    ('sizes', '#include <functional>\n#include <memory>\nstatic_assert(sizeof(std::function<void(int)>) == 64);\n'
     'static_assert(sizeof(std::unique_ptr<int>) == 8 && sizeof(int*) == 8);\nstatic_assert(sizeof(void(*)(int)) == 8);\n', 'ok', ''),
]
