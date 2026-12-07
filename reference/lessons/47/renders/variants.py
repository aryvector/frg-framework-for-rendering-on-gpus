# Lesson 47: the page blocks that are not run, the wrong versions its By-hand answers describe, and what cl (MSVC
# 19.51, TestEngine.bat's flags) says about the line Step 12's reminder warns of. Read by frgtools/traces.py 47.
# Each wrong version is one change to the lesson's answer (answer/src/Pipelines/...), linked before the reference.
P = 'answer:src/Pipelines/Pipeline.cpp'
G = 'answer:src/Pipelines/GraphicsPipelineBuilder.cpp'

NOT_CODE = {
    'cd frg': 'commands for the terminal',
}

VARIANTS = [
    # Step 9
    ('exactly32_toosmall', P, '    if (blob.size() < 32u)\n', '    if (blob.size() <= 32u)\n'),
    ('device_first', P,
     '    if (saved.vendorId != device.vendorId)\n        return CacheVerdict::WrongVendor;\n'
     '    if (saved.deviceId != device.deviceId)\n        return CacheVerdict::WrongDevice;\n',
     '    if (saved.deviceId != device.deviceId)\n        return CacheVerdict::WrongDevice;\n'
     '    if (saved.vendorId != device.vendorId)\n        return CacheVerdict::WrongVendor;\n'),
    ('uuid8', P, 'std::memcmp(saved.uuid, device.uuid, 16u)', 'std::memcmp(saved.uuid, device.uuid, 8u)'),
    ('vendor_device_swapped', P,
     'std::memcpy(&saved.vendorId, blob.data() + 8u, 4u);\n    std::memcpy(&saved.deviceId, blob.data() + 12u, 4u);',
     'std::memcpy(&saved.vendorId, blob.data() + 12u, 4u);\n    std::memcpy(&saved.deviceId, blob.data() + 8u, 4u);'),
    ('cast_reads', P,
     '    std::memcpy(&saved.headerSize, blob.data(), 4u);\n'
     '    std::memcpy(&saved.headerVersion, blob.data() + 4u, 4u);\n'
     '    std::memcpy(&saved.vendorId, blob.data() + 8u, 4u);\n'
     '    std::memcpy(&saved.deviceId, blob.data() + 12u, 4u);\n',
     '    saved.headerSize = *reinterpret_cast<const uint32_t*>(blob.data());\n'
     '    saved.headerVersion = *reinterpret_cast<const uint32_t*>(blob.data() + 4u);\n'
     '    saved.vendorId = *reinterpret_cast<const uint32_t*>(blob.data() + 8u);\n'
     '    saved.deviceId = *reinterpret_cast<const uint32_t*>(blob.data() + 12u);\n'),
    # Step 10
    ('flags_dropped', P, '    info.flags = flags;\n', ''),
    ('deleter_nothing', P, '        vkDestroyPipelineCache(owner, handle, nullptr);', '        (void)owner;'),
    ('create_not_logged', P,
     '"vkCreatePipelineCache", result);\n        LogError() << LogCategory() << error << End();\n',
     '"vkCreatePipelineCache", result);\n'),
    # Step 11
    ('save_path_as_given', P,
     'const std::string full = std::filesystem::absolute(path).generic_string();\n    auto fail',
     'const std::string full = path.generic_string();\n    auto fail'),
    ('write_not_checked', P,
     'if (!out || !out.write(bytes.data(), static_cast<std::streamsize>(size)))',
     'if (!out.write(bytes.data(), static_cast<std::streamsize>(size)) && false)'),
    ('save_logged_twice', P,
     'LogError() << LogCategory() << error << End();   // logged once, here',
     'LogError() << LogCategory() << error << End(); LogError() << LogCategory() << error << End();'),
    # Step 12
    ('no_inspect', P, 'verdict != CacheVerdict::Usable)', 'verdict != CacheVerdict::Usable && false)'),
    ('headerof_no_vendor', P, '    header.vendorId = properties.vendorID;\n', ''),
    ('missing_is_error', P,
     '" " << why << ": starting empty" << End();\n        return Create(device);',
     '" " << why << ": starting empty" << End();\n        return Error(ErrorCode::FileNotFound, full);'),
    ('one_message', P,
     '    case CacheVerdict::WrongUuid: return "was saved by another driver version";\n'
     '    case CacheVerdict::WrongVendor:\n    case CacheVerdict::WrongDevice: return "was saved on another GPU";\n', ''),
    # Step 13
    ('setcache_raw_ignored', G, '    desc_.cache = cache;', '    (void)cache;'),
]

COMPILES = [
    ('vexing_parse',
     '#include <fstream>\n#include <iterator>\n#include <string>\nint main()\n{\n'
     '    std::ifstream in("x", std::ios::binary);\n'
     '    std::string text(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());\n'
     '    return static_cast<int>(text.size());\n}\n',
     'error', "error C2228: left of '.size' must have class/struct/union"),
]
