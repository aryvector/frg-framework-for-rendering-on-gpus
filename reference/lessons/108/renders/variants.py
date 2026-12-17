# Lesson 108: the page blocks that are not run, the wrong versions its By-hand answers describe, and what cl says.
# Read by frgtools/traces.py 108. Each wrong version is one change to the answer's Diagnostics.cpp.
A = 'answer:src/Debug/Diagnostics.cpp'
OVERLAP = '            if (k.size > 0u && r.lower <= k.address + (k.size - 1u) && k.address <= r.upper)   // the two ranges overlap'
UNMATCHED = '            problems.push_back("a label ended with none open on the queue (VUID-vkCmdEndDebugUtilsLabelEXT-commandBuffer-01912)");'

NOT_CODE = {
    'cd frg': 'commands for the terminal',
}

VARIANTS = [
    # Step 7
    ('load_no_check', A,
     '    if (!out.name_ || !out.begin_ || !out.end_ || !out.insert_ || !out.queueBegin_ || !out.queueEnd_)\n        return Error',
     '    if (false)\n        return Error'),
    ('name_never', A, '    return name_(device, &info);', '    (void)device;\n    return VK_SUCCESS;'),
    ('type_ignored', A, '    info.objectType = type;', '    info.objectType = VK_OBJECT_TYPE_UNKNOWN;'),
    ('result_dropped', A, '    return name_(device, &info);', '    name_(device, &info);\n    return VK_SUCCESS;'),
    ('colour_ignored', A, '    std::memcpy(label.color, colour.data(), sizeof label.color);\n', ''),
    ('insert_never', A, '    insert_(cmd, &label);', '    (void)label;'),
    ('end_never', A, '{\n    end_(cmd);\n}', '{\n    (void)cmd;\n}'),
    ('queue_begin_never', A, '    queueBegin_(queue, &label);', '    (void)label;'),
    ('queue_end_never', A, '    queueEnd_(queue);', '    (void)queue;'),
    # Step 8
    ('stack_per_cb', A, '    std::vector<std::string> problems;\n', '    open_.clear();\n    std::vector<std::string> problems;\n'),
    ('outermost_ended', A, '        open_.pop_back();   // the innermost', '        open_.erase(open_.begin());'),
    ('unmatched_not_reported', A, UNMATCHED, ''),
    ('break_after_unmatched', A, UNMATCHED + '\n            continue;', UNMATCHED + '\n            break;'),
    ('open_reported', A, '    }\n    return problems;',
     '    }\n    if (!open_.empty()) problems.push_back("a label left open at the end of a command buffer");\n    return problems;'),
    ('innermost_first', A, '    for (const std::string& name : open_) where += (where.empty() ? "" : " > ") + name;',
     '    for (auto it = open_.rbegin(); it != open_.rend(); ++it) where += (where.empty() ? "" : " > ") + *it;'),
    ('any_error', A, '    return result == VK_ERROR_DEVICE_LOST;', '    return result < 0;'),
    # Step 9
    ('ext_never_found', A,
     '        if (std::strcmp(e.extensionName, VK_EXT_DEVICE_FAULT_EXTENSION_NAME) == 0) support.extension = true;', ''),
    ('features_without_ext', A, '    if (!support.extension) return support;\n', ''),
    ('precision0_kept', A, '    const VkDeviceSize p = precision == 0u ? 1u : precision;', '    const VkDeviceSize p = precision;'),
    ('upper_by_adding', A, '    return AddressRange{reported & ~(p - 1u), reported | (p - 1u)};',
     '    return AddressRange{reported & ~(p - 1u), (reported & ~(p - 1u)) + p};'),
    ('reported_as_lower', A, '    return AddressRange{reported & ~(p - 1u), reported | (p - 1u)};',
     '    return AddressRange{reported, reported | (p - 1u)};'),
    ('no_prefix', A, '    lines.push_back("device fault: " + std::string(description));',
     '    lines.push_back(std::string(description));'),
    ('only_first_region', A, '''                in += (in.empty() ? "" : ", ") + ("'" + k.name + "'");''',
     '''                { in += (in.empty() ? "" : ", ") + ("'" + k.name + "'"); break; }'''),
    ('decimal', A, '"0x%llx"', '"0x%llu"'),
    ('execute_as_read', A,
     'case VK_DEVICE_FAULT_ADDRESS_TYPE_EXECUTE_INVALID_EXT: return "VK_DEVICE_FAULT_ADDRESS_TYPE_EXECUTE_INVALID_EXT";',
     'case VK_DEVICE_FAULT_ADDRESS_TYPE_EXECUTE_INVALID_EXT: return "VK_DEVICE_FAULT_ADDRESS_TYPE_READ_INVALID_EXT";'),
    ('by_reported_only', A, OVERLAP,
     '            if (k.size > 0u && a.reportedAddress >= k.address && a.reportedAddress < k.address + k.size)'),
    ('last_byte_lt', A, OVERLAP,
     '            if (k.size > 0u && r.lower < k.address + (k.size - 1u) && k.address <= r.upper)'),
    ('end_by_size', A, OVERLAP, '            if (k.size > 0u && r.lower < k.address + k.size && k.address <= r.upper)'),
    ('size0', A, OVERLAP, '            if (r.lower <= k.address + (k.size - 1u) && k.address <= r.upper)'),
    ('vendor_dropped', A, '    for (const VkDeviceFaultVendorInfoEXT& v : vendor)\n        lines.push_back',
     '    for (const VkDeviceFaultVendorInfoEXT& v : vendor)\n        if (false) lines.push_back'),
]

COMPILES = [
    # Step 7, Need a reminder: a C array cannot be assigned from a std::array
    ('colour_assigned',
     '#include <vulkan/vulkan.h>\n#include <array>\n'
     'void f(VkDebugUtilsLabelEXT& label, std::array<float, 4> colour) { label.color = colour; }\n',
     'error', "error C3863: array type 'float [4]' is not assignable"),
    # Step 8, Also required: IsDeviceLost defined without the header's noexcept
    ('noexcept_dropped',
     '#include <Debug/Diagnostics.hpp>\nnamespace FRG::Debug\n{\n'
     'bool IsDeviceLost(VkResult result)\n{\n    return result == VK_ERROR_DEVICE_LOST;\n}\n}\n',
     'error', "error C2382: 'FRG::Debug::IsDeviceLost': redefinition; different exception specifications"),
]
