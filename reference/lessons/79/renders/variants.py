# Lesson 79: the page blocks that are not run, the wrong versions its By-hand answers and further cases describe, and
# what cl says of Step 11's headers. Read by frgtools/traces.py 79. Each wrong version is one change to the lesson's
# answer file (answer/src), which is linked before the reference engine, so the answer's definitions are the ones that
# run. The GPU traces run on the AMD Radeon RX 9070 XT, chosen as the only Vulkan device: run traces.py 79 that way.
A = 'answer:src/GpuMemory/ExternalMemory.cpp'

NOT_CODE = {
    'cd frg': 'commands for the terminal',
}

FD_LOOP = ('        for (const std::string& p : problems) detail += (detail.empty() ? "" : "; ") + p;\n'
           '        return Error(ErrorCode::InvalidArgument, detail);\n    }\n    VkImportMemoryFdInfoKHR')
NT_LOOP = FD_LOOP.replace('VkImportMemoryFdInfoKHR', 'VkImportMemoryWin32' + 'HandleInfoKHR')
ONE = '        detail = problems[0];\n'

VARIANTS = [
    # Step 7
    ('export_bit_as_import', A,
     '    return {(f & VK_EXTERNAL_MEMORY_FEATURE_EXPORTABLE_BIT) != 0u, (f & VK_EXTERNAL_MEMORY_FEATURE_IMPORTABLE_BIT) != 0u,\n'
     '            (f & VK_EXTERNAL_MEMORY_FEATURE_DEDICATED_ONLY_BIT) != 0u};',
     '    return {(f & VK_EXTERNAL_MEMORY_FEATURE_EXPORTABLE_BIT) != 0u, (f & VK_EXTERNAL_MEMORY_FEATURE_EXPORTABLE_BIT) != 0u,\n'
     '            (f & VK_EXTERNAL_MEMORY_FEATURE_DEDICATED_ONLY_BIT) != 0u};'),
    ('dedicated_never', A, '            (f & VK_EXTERNAL_MEMORY_FEATURE_DEDICATED_ONLY_BIT) != 0u};', '            false};'),
    ('semaphore_always_exportable', A,
     '    return {(f & VK_EXTERNAL_SEMAPHORE_FEATURE_EXPORTABLE_BIT) != 0u, (f & VK_EXTERNAL_SEMAPHORE_FEATURE_IMPORTABLE_BIT) != 0u,\n'
     '            false};',
     '    return {true, (f & VK_EXTERNAL_SEMAPHORE_FEATURE_IMPORTABLE_BIT) != 0u, false};'),
    # Step 8
    ('win32_handle_not_checked', A,
     '    if (windows && exported.win32Handle == nullptr)\n        problems.push_back("no handle: none was exported, or it was closed");\n', ''),
    ('kmt_left_out', A,
     '    const bool windows = exported.handleType == VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_WIN32_BIT ||\n'
     '                         exported.handleType == VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_WIN32_KMT_BIT;',
     '    const bool windows = exported.handleType == VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_WIN32_BIT;'),
    ('opaque_rules_fd_only', A, '    if (windows || exported.handleType == VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_FD_BIT)',
     '    if (exported.handleType == VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_FD_BIT)'),
    ('vuid_01742_for_windows', A, '        const std::string vuid = windows ? "01743" : "01742";',
     '        const std::string vuid = "01742";'),
    ('size_larger_allowed', A, '        if (import.allocationSize != exported.allocationSize)',
     '        if (import.allocationSize < exported.allocationSize)'),
    ('driver_before_device', A,
     '        if (exported.ids.device != import.ids.device)\n'
     '            problems.push_back("the deviceUUIDs differ: an opaque handle crosses only to the same device");\n'
     '        if (exported.ids.driver != import.ids.driver)\n'
     '            problems.push_back("the driverUUIDs differ: an opaque handle crosses only to the same driver build");',
     '        if (exported.ids.driver != import.ids.driver)\n'
     '            problems.push_back("the driverUUIDs differ: an opaque handle crosses only to the same driver build");\n'
     '        if (exported.ids.device != import.ids.device)\n'
     '            problems.push_back("the deviceUUIDs differ: an opaque handle crosses only to the same device");'),
    # Step 9
    ('properties_any_of', A,
     '           !(((requirements.memoryTypeBits >> type) & 1u) && (memory.memoryTypes[type].propertyFlags & properties) == properties))',
     '           !(((requirements.memoryTypeBits >> type) & 1u) && (properties == 0u || (memory.memoryTypes[type].propertyFlags & properties) != 0u)))'),
    # Step 10
    ('fd_taken_on_refusal', A, '        return Error(ErrorCode::InvalidArgument, detail);\n    }\n    VkImportMemoryFdInfoKHR',
     '        exported.fd = -1;\n        return Error(ErrorCode::InvalidArgument, detail);\n    }\n    VkImportMemoryFdInfoKHR'),
    ('fd_first_problem_only', A, FD_LOOP, FD_LOOP.replace(FD_LOOP.splitlines(True)[0], ONE)),
    # Step 11
    ('nt_type_not_set', A, '    out.handleType = VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_WIN32_BIT;\n    HANDLE handle', '    HANDLE handle'),
    ('nt_first_problem_only', A, NT_LOOP, NT_LOOP.replace(NT_LOOP.splitlines(True)[0], ONE)),
    ('nt_check_skipped', A,
     '    if (!problems.empty())\n    {\n        std::string detail;\n' + NT_LOOP,
     '    if (false)\n    {\n        std::string detail;\n' + NT_LOOP),
]

COMPILES = [
    # Step 11: vulkan_win32.h names Windows' types without including windows.h
    ('win32_header_alone', '#include <vulkan/vulkan.h>\n#include <vulkan/vulkan_win32.h>\n', 'error',
     "error C3646: 'hinstance': unknown override specifier"),
    # Step 11: windows.h makes near (and far) macros
    ('near_is_a_macro', '#define WIN32_LEAN_AND_MEAN\n#define NOMINMAX\n#include <windows.h>\nint near = 1;\n', 'error',
     "error C2513: 'int': no variable declared before '='"),
    # Step 11: without NOMINMAX, windows.h's min macro breaks std::min
    ('min_without_nominmax', '#define WIN32_LEAN_AND_MEAN\n#include <windows.h>\n#include <algorithm>\n'
     'int f() { return std::min(1, 2); }\n', 'error', "error C2589: '(': illegal token on right side of '::'"),
    # Step 11: a second, different definition of WIN32_LEAN_AND_MEAN
    ('lean_defined_twice', '#define WIN32_LEAN_AND_MEAN 1\n#define WIN32_LEAN_AND_MEAN\n', 'warning',
     "warning C4005: 'WIN32_LEAN_AND_MEAN': macro redefinition"),
]
