# Lesson 26: the page blocks that are not run, and the wrong versions its By-hand answers describe. Read by
# frgtools/traces.py 26. Each wrong version is one change to one of the lesson's answer files (answer/src), which are
# linked before the reference engine, so the answer's definitions are the ones that run.
from pathlib import Path

A = Path(__file__).resolve().parents[1] / 'answer'
I = 'answer:src/Resources/Image.cpp'
S = 'answer:src/Resources/Sampler.cpp'
D = 'answer:src/Devices/Device.cpp'
Y = 'answer:src/Sync/Sync.cpp'

COMPILES = [
    # Step 16's reminder: the default argument written again on the definition
    ('default_again', '#include <Resources/Image.hpp>\nnamespace FRG::Resources {\n'
     'ImageBuilder& ImageBuilder::SetExtent(uint32_t width, uint32_t height, uint32_t depth = 1u)\n'
     '{ (void)width; (void)height; (void)depth; return *this; }\n}\n',
     'error', "error C2572: 'FRG::Resources::ImageBuilder::SetExtent': redefinition of default argument: parameter 1"),
]

NOT_CODE = {
    'cd frg': 'commands for the terminal',
}

# Two wrong versions move a block: built from the answer's own text, so the block moved is exactly the answer's.
_img = (A / 'src/Resources/Image.cpp').read_text()
_refuse = ('    if (newLayout == VK_IMAGE_LAYOUT_UNDEFINED || newLayout == VK_IMAGE_LAYOUT_PREINITIALIZED)\n'
           '        return m;\n')
_start = _img.index(_refuse)
_end = _img.index('    m.valid = true;\n    return m;\n', _start) + len('    m.valid = true;\n    return m;\n')
_old_refuse = _img[_start:_end]
_new_refuse = (_old_refuse.replace(_refuse, '')
               .replace('    m.valid = true;\n',
                        '    m.valid = !(newLayout == VK_IMAGE_LAYOUT_UNDEFINED || newLayout == VK_IMAGE_LAYOUT_PREINITIALIZED);\n'))

_smp = (A / 'src/Resources/Sampler.cpp').read_text()
_rules = ('    if (const auto problems = ValidateSampler(desc_); !problems.empty())\n'
          '        return fail(ErrorCode::InvalidArgument, "the sampler is not valid:", problems);\n')
_device = ('    if (const auto missing = MissingSamplerSupport(desc_, device.EnabledFeatures(), device.Properties().limits); !missing.empty())\n'
           '        return fail(ErrorCode::FeatureUnsupported, "the device cannot make the sampler:", missing);\n')
assert (_rules + _device) in _smp

VARIANTS = [
    # Step 12
    ('mip_one_long', I, '    while (side > 1u)\n', '    while (side > 0u)\n'),
    ('mip_shorter', I, 'uint32_t side = std::max(extent.width, extent.height);', 'uint32_t side = std::min(extent.width, extent.height);'),
    ('stencil_colour', I, '    case VK_FORMAT_S8_UINT:\n        return VK_IMAGE_ASPECT_STENCIL_BIT;\n', ''),
    # Step 13
    ('refuse_last', I, _old_refuse, _new_refuse),
    ('dst_no_write', I, '        m.srcAccess = VK_ACCESS_2_TRANSFER_WRITE_BIT;\n', '        m.srcAccess = VK_ACCESS_2_NONE;\n'),
    # Step 14
    ('range_whole', I, '    barrier.subresourceRange = range;',
     '    barrier.subresourceRange = {range.aspectMask, 0u, VK_REMAINING_MIP_LEVELS, 0u, VK_REMAINING_ARRAY_LAYERS};'),
    ('refused_recorded', I, '        return;                                                 // nothing recorded\n', ''),
    # Step 15
    ('host_nothing', I, '    dependency.pMemoryBarriers = &barrier;\n    vkCmdPipelineBarrier2(commandBuffer, &dependency);\n}\n//@@ end\n//@@ step 16',
     '    dependency.pMemoryBarriers = &barrier;\n}\n//@@ end\n//@@ step 16'),
    # Step 16
    ('usage_replaced', I, '    desc_.usage |= usage;', '    desc_.usage = usage;'),
    ('ext_no_depth', I, '    info.extent = {desc.extent.width, desc.extent.height, desc.depth};',
     '    info.extent = {desc.extent.width, desc.extent.height, 1u};'),
    # Step 17
    ('asked_ignored', I, '    if (desc.viewType != VK_IMAGE_VIEW_TYPE_MAX_ENUM)\n        return desc.viewType;', ''),
    ('cube_any', I, ' && desc.arrayLayers % 6u == 0u', ''),
    # Step 18
    ('align_page', I, 'std::max(requirements.alignment, page)', 'page'),
    # Step 19
    ('move_keeps_allocator', I,
     '    other.allocator_ = nullptr;                                 // the source returns nothing when it is destroyed\n'
     '    other.allocation_ = {};\n', ''),
    ('assign_keeps_old', I,
     '        view_.Reset();                                          // what this image held goes first, as in the destructor\n'
     '        image_.Reset();\n        if (allocator_)\n            allocator_->Free(allocation_);\n', ''),
    # Step 20
    ('wrap_not_marked', I, '    image.borrowed_ = true;', '    image.borrowed_ = false;'),
    # Step 21
    ('row_missing', D, '    {&DeviceFeatures::imageCubeArray, &VkPhysicalDeviceFeatures::imageCubeArray, "imageCubeArray"},\n', ''),
    # Step 22
    ('first_only', S, '01077)");\n    return problems;',
     '01077)");\n    problems.resize(std::min<size_t>(problems.size(), 1u));\n    return problems;'),
    ('w_too', S, '    if (!Clamps(desc.addressU) || !Clamps(desc.addressV))', '    if (!Clamps(desc.addressU) || !Clamps(desc.addressV) || !Clamps(desc.addressW))'),
    # Step 23
    ('limit_inclusive', S, '    if (desc.maxAnisotropy > limits.maxSamplerAnisotropy)', '    if (desc.maxAnisotropy >= limits.maxSamplerAnisotropy)'),
    # Step 24
    ('build_order', S, _rules + _device, _device + _rules),
    # Step 25
    ('membar_nothing', Y, '    dependency.pMemoryBarriers = &barrier;\n    vkCmdPipelineBarrier2(commandBuffer, &dependency);\n}\n\nVkBufferMemoryBarrier2',
     '    dependency.pMemoryBarriers = &barrier;\n}\n\nVkBufferMemoryBarrier2'),
    ('membar_no_src_access', Y, '    barrier.srcAccessMask = srcAccess;                    // ...',
     '    barrier.srcAccessMask = VK_ACCESS_2_NONE;                    // ...'),
    # Step 26
    ('readback_no_return', I,
     '        if (move)\n            TransitionImage(cb, image, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, layout);\n', ''),
]
