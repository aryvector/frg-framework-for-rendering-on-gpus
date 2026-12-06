# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 26's mutations: each one a change to the reference engine's Lesson 26 code (refimpl.cpp), a mistake a learner
could make against one of the page's rules, and one to a given header (DepthTarget.hpp). Test26Images.cpp must catch
every one, except those marked (passes), which no test of this lesson can see: the page says "checked only by reading
it" for each. Under a mutation's line, indented, any crash lines it printed.
    python mutations.py <course folder> > mutations.out      (Git Bash or cmd; TestEngine.bat finds cl)
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (validation layer 1.4.357)
and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, as TestEngine.bat builds: cl, /W3.
Each mutation edits refimpl.cpp (or the header), puts it in a copy of the course's frg/ as its only source
(src/Reference.cpp), and runs TestEngine.bat 26 there, as the learner runs it from a Windows prompt (Git's Unix tools
off PATH). The reference's headers are copied over the course's once, before the first run. TestEngine.bat builds
every file again on each run. A run still going after LIMIT seconds is ended with taskkill /T /F, and what it printed
up to then is reported. ONLY='name|name' runs only those (a name that matches none runs only "unchanged").
PART=k/n runs every n-th mutation from the k-th (part 1 also runs "unchanged"). DRYRUN=1 checks every search string
and stops before any compile. SHOW='regex' prints the output lines it matches under each mutation. A mutation is a
list of (search, replace) pairs; each search string must occur exactly once in the file it changes.
Verdicts: CAUGHT (a test fails or crashes, or the whole run crashes), MISSED (every test passes), WAITS (a function is
still to write), NOT BUILT (the mutation itself is wrong), NO COUNT (no summary line: nothing to count).
Names start with the build step whose rules they break (FRG edition, 13 November 2026); the first fourteen are the
earlier edition's, renamed. Moved to Windows on 4 December 2026, with the search strings brought up to the reference's
present text, and the hand-made changes of 25 and 26 November (the range form, the two depth read-only rows, the
buffer barrier's bytes, DepthTarget's aspect) added to the list."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path

C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
SRC = (H / 'refimpl.cpp').read_text(encoding='utf-8')
LIMIT = 900   # seconds: a run builds every file again first
# Pieces of refimpl.cpp that occur more than once alone, taken with enough around them to be unique.
WHOLE_MAKE = '    return MakeImageBarrier(image, VkImageSubresourceRange{aspect, 0u, VK_REMAINING_MIP_LEVELS, 0u, VK_REMAINING_ARRAY_LAYERS}, oldLayout, newLayout);'
WHOLE_REC = '    TransitionImage(cb, image, VkImageSubresourceRange{aspect, 0u, VK_REMAINING_MIP_LEVELS, 0u, VK_REMAINING_ARRAY_LAYERS}, oldLayout, newLayout);'
REFUSE = ('    if (!ComputeBarrierMasks(oldLayout, newLayout).valid) { AssertionFailed("a layout an image can move into", '
          '"a transition to UNDEFINED or PREINITIALIZED"); return; }\n    const VkImageMemoryBarrier2 b = MakeImageBarrier(image, range, oldLayout, newLayout);')
MEM_MASKS = ('    barrier.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER_2;\n    barrier.srcStageMask = srcStage; barrier.srcAccessMask = srcAccess;\n'
             '    barrier.dstStageMask = dstStage; barrier.dstAccessMask = dstAccess;')
MEM_END = ('    dependency.memoryBarrierCount = 1u;\n    dependency.pMemoryBarriers = &barrier;\n'
           '    vkCmdPipelineBarrier2(commandBuffer, &dependency);\n}\nVkBufferMemoryBarrier2 MakeBufferBarrier(')
M = [
    # ---- the earlier edition's fourteen
    ('16 extent: a depth of 0 not refused',
     [('    if (w == 0u || h == 0u || dep == 0u) { AssertionFailed("extent > 0"', '    if (w == 0u || h == 0u) { AssertionFailed("extent > 0"')]),
    ('16 create info: depth not passed',
     [('i.extent = {d.extent.width, d.extent.height, d.depth};', 'i.extent = {d.extent.width, d.extent.height, 1u};')]),
    ('19 view: DEPTH_STENCIL_ATTACHMENT gets no view',
     [('VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT\n                     | VK_IMAGE_USAGE_TRANSIENT_ATTACHMENT_BIT',
       'VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT\n                     | VK_IMAGE_USAGE_TRANSIENT_ATTACHMENT_BIT')]),
    ('19 view: STORAGE gets no view',
     [('return (usage & (VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT',
       'return (usage & (VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT')]),
    ('19 view: TRANSIENT_ATTACHMENT left out (passes)',
     [('VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT\n                     | VK_IMAGE_USAGE_TRANSIENT_ATTACHMENT_BIT | VK_IMAGE_USAGE_INPUT_ATTACHMENT_BIT',
       'VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT\n                     | VK_IMAGE_USAGE_INPUT_ATTACHMENT_BIT')]),
    ('19 view: INPUT_ATTACHMENT gets no view',
     [('| VK_IMAGE_USAGE_TRANSIENT_ATTACHMENT_BIT | VK_IMAGE_USAGE_INPUT_ATTACHMENT_BIT)) != 0u;', '| VK_IMAGE_USAGE_TRANSIENT_ATTACHMENT_BIT)) != 0u;')]),
    ('19 create: the requirements, not the shape (passes)',
     [('    const MemoryShape shape = ImageMemoryShape(req, device.Properties().limits.bufferImageGranularity, desc.tiling);   // Lesson 26',
       '    const MemoryShape shape{req.size, req.alignment};')]),
    ('12 aspect: S8_UINT taken as colour',
     [('        case VK_FORMAT_S8_UINT: return VK_IMAGE_ASPECT_STENCIL_BIT;', '')]),
    ('17 view type: 7 layers taken as a cube array',
     [('if ((d.flags & VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT) && d.arrayLayers >= 6u && d.arrayLayers % 6u == 0u)',
       'if ((d.flags & VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT) && d.arrayLayers >= 6u)')]),
    ('12 mips: one level too many',
     [('    uint32_t levels = 1u;\n    while (d > 1u) { d >>= 1u; ++levels; }', '    uint32_t levels = 2u;\n    while (d > 1u) { d >>= 1u; ++levels; }')]),
    ('13 barrier: TRANSFER_DST source without its write',
     [('case VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL: m.srcStage = VK_PIPELINE_STAGE_2_TRANSFER_BIT; m.srcAccess = VK_ACCESS_2_TRANSFER_WRITE_BIT; break;',
       'case VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL: m.srcStage = VK_PIPELINE_STAGE_2_TRANSFER_BIT; m.srcAccess = VK_ACCESS_2_NONE; break;')]),
    ('22 sampler: anisotropy never enabled',
     [('i.anisotropyEnable = d.maxAnisotropy > 1.0f ? VK_TRUE : VK_FALSE;', 'i.anisotropyEnable = VK_FALSE;')]),
    ('22 sampler: comparison not refused with unnormalised coordinates',
     [('    if (d.compareEnable) p.push_back("unnormalised coordinates cannot use comparison', '    if (false) p.push_back("unnormalised coordinates cannot use comparison')]),
    ('23 sampler: the device limit not checked',
     [('    if (d.maxAnisotropy > limits.maxSamplerAnisotropy) {', '    if (false) {')]),

    # ---- Step 12: mip chains and aspects
    ('12 mips: the width alone',
     [('    uint32_t d = e.width > e.height ? e.width : e.height;\n    uint32_t levels = 1u;',
       '    uint32_t d = e.width;\n    uint32_t levels = 1u;')]),
    ('12 mips: halving rounds up',
     [('    while (d > 1u) { d >>= 1u; ++levels; }\n    return levels;', '    while (d > 1u) { d = (d + 1u) >> 1u; ++levels; }\n    return levels;')]),
    ('12 aspect: X8_D24 taken as colour',
     [('        case VK_FORMAT_D16_UNORM: case VK_FORMAT_X8_D24_UNORM_PACK32:\n        case VK_FORMAT_D32_SFLOAT: return VK_IMAGE_ASPECT_DEPTH_BIT;',
       '        case VK_FORMAT_D16_UNORM:\n        case VK_FORMAT_D32_SFLOAT: return VK_IMAGE_ASPECT_DEPTH_BIT;')]),
    ('12 aspect: depth and stencil formats give depth alone',
     [('            return VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT;\n        case VK_FORMAT_S8_UINT:',
       '            return VK_IMAGE_ASPECT_DEPTH_BIT;\n        case VK_FORMAT_S8_UINT:')]),

    # ---- Step 13: the barrier table
    ('13 refusal: PREINITIALIZED not refused',
     [('    if (n == VK_IMAGE_LAYOUT_UNDEFINED || n == VK_IMAGE_LAYOUT_PREINITIALIZED) return m;',
       '    if (n == VK_IMAGE_LAYOUT_UNDEFINED) return m;')]),
    ('13 read: SHADER_READ_ONLY source access SHADER_READ',
     [('case VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL: m.srcStage = kShaders; m.srcAccess = VK_ACCESS_2_NONE; break;',
       'case VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL: m.srcStage = kShaders; m.srcAccess = VK_ACCESS_2_SHADER_READ_BIT; break;')]),
    ('13 colour: destination without COLOR_ATTACHMENT_READ',
     [('        m.dstAccess = VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT; break;',
       '        m.dstAccess = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT; break;')]),
    ('13 depth: source at EARLY_FRAGMENT_TESTS only',
     [('        m.srcStage = kTests; m.srcAccess = VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT; break;',
       '        m.srcStage = VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT; m.srcAccess = VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT; break;')]),
    ('13 present: destination stage NONE',
     [('case VK_IMAGE_LAYOUT_PRESENT_SRC_KHR: m.dstStage = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT; m.dstAccess = VK_ACCESS_2_NONE; break;',
       'case VK_IMAGE_LAYOUT_PRESENT_SRC_KHR: m.dstStage = VK_PIPELINE_STAGE_2_NONE; m.dstAccess = VK_ACCESS_2_NONE; break;')]),
    ('13 other: destination without MEMORY_READ',
     [('default: m.dstStage = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT; m.dstAccess = VK_ACCESS_2_MEMORY_READ_BIT | VK_ACCESS_2_MEMORY_WRITE_BIT; break;',
       'default: m.dstStage = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT; m.dstAccess = VK_ACCESS_2_MEMORY_WRITE_BIT; break;')]),
    ('13 same layout: refused as no change',
     [('    if (n == VK_IMAGE_LAYOUT_UNDEFINED || n == VK_IMAGE_LAYOUT_PREINITIALIZED) return m;',
       '    if (n == VK_IMAGE_LAYOUT_UNDEFINED || n == VK_IMAGE_LAYOUT_PREINITIALIZED || o == n) return m;')]),
    ('13 rows: the two depth read-only rows left out, in both halves',
     [('    case VK_IMAGE_LAYOUT_DEPTH_READ_ONLY_OPTIMAL: case VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL:\n'
       '        m.srcStage = kTests | kShaders; m.srcAccess = VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT; break;   // STORE writes\n', ''),
      ('    case VK_IMAGE_LAYOUT_DEPTH_READ_ONLY_OPTIMAL: case VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL:\n'
       '        m.dstStage = kTests | kShaders; m.dstAccess = VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_2_SHADER_READ_BIT; break;\n', '')]),

    # ---- Step 14: the barrier, recorded
    # The whole-image forms of MakeImageBarrier and TransitionImage each name the whole range: a mistake in it is made in both.
    ('14 range: level 0 only',
     [(WHOLE_MAKE, WHOLE_MAKE.replace('0u, VK_REMAINING_MIP_LEVELS,', '0u, 1u,')),
      (WHOLE_REC, WHOLE_REC.replace('0u, VK_REMAINING_MIP_LEVELS,', '0u, 1u,'))]),
    ('14 range: the colour aspect always',
     [(WHOLE_MAKE, WHOLE_MAKE.replace('{aspect,', '{VK_IMAGE_ASPECT_COLOR_BIT,')),
      (WHOLE_REC, WHOLE_REC.replace('{aspect,', '{VK_IMAGE_ASPECT_COLOR_BIT,'))]),
    ('14 range form: the whole image, whatever range it is given',
     [('    b.subresourceRange = range;', '    b.subresourceRange = {range.aspectMask, 0u, VK_REMAINING_MIP_LEVELS, 0u, VK_REMAINING_ARRAY_LAYERS};')]),
    ('14 families: 0, not IGNORED',
     [('    b.srcQueueFamilyIndex = b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED; b.image = image;',
       '    b.srcQueueFamilyIndex = b.dstQueueFamilyIndex = 0u; b.image = image;')]),
    ('14 masks: destination access from the source half',
     [('b.dstStageMask = m.dstStage; b.dstAccessMask = m.dstAccess;\n    b.oldLayout = oldLayout;',
       'b.dstStageMask = m.dstStage; b.dstAccessMask = m.srcAccess;\n    b.oldLayout = oldLayout;')]),
    ('14 refused move: recorded anyway',
     [(REFUSE, REFUSE.replace('"a transition to UNDEFINED or PREINITIALIZED"); return; }', '"a transition to UNDEFINED or PREINITIALIZED"); }'))]),
    ('14 refused move: no assertion',
     [(REFUSE, REFUSE.replace('AssertionFailed("a layout an image can move into", "a transition to UNDEFINED or PREINITIALIZED"); return; }', 'return; }'))]),
    ('14 record: no barrier recorded',
     [('VkDependencyInfo d{}; d.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO; d.imageMemoryBarrierCount = 1u; d.pImageMemoryBarriers = &b;\n    vkCmdPipelineBarrier2(cb, &d);',
       'VkDependencyInfo d{}; d.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO; d.imageMemoryBarrierCount = 1u; d.pImageMemoryBarriers = &b;\n    (void)d;')]),

    # ---- Step 15: the read-back barrier
    ('15 host: HOST_WRITE for HOST_READ',
     [('b.dstStageMask = VK_PIPELINE_STAGE_2_HOST_BIT; b.dstAccessMask = VK_ACCESS_2_HOST_READ_BIT;',
       'b.dstStageMask = VK_PIPELINE_STAGE_2_HOST_BIT; b.dstAccessMask = VK_ACCESS_2_HOST_WRITE_BIT;')]),
    ('15 host: the write access dropped',
     [('    b.srcStageMask = writeStage; b.srcAccessMask = writeAccess; b.dstStageMask = VK_PIPELINE_STAGE_2_HOST_BIT;',
       '    b.srcStageMask = writeStage; b.srcAccessMask = VK_ACCESS_2_NONE; b.dstStageMask = VK_PIPELINE_STAGE_2_HOST_BIT;')]),
    ('15 record: no host-read barrier recorded (passes)',
     [('VkDependencyInfo d{}; d.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO; d.memoryBarrierCount = 1u; d.pMemoryBarriers = &b;\n    vkCmdPipelineBarrier2(cb, &d);',
       'VkDependencyInfo d{}; d.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO; d.memoryBarrierCount = 1u; d.pMemoryBarriers = &b;\n    (void)d;')]),

    # ---- Step 16: the image described
    ('16 sharing: CONCURRENT for one family',
     [('    if (d.queueFamilies.size() >= 2u) { i.sharingMode = VK_SHARING_MODE_CONCURRENT;',
       '    if (d.queueFamilies.size() >= 1u) { i.sharingMode = VK_SHARING_MODE_CONCURRENT;')]),
    ('16 create info: initial layout not copied',
     [('    i.initialLayout = d.initialLayout;\n    return i;\n}\nVkImageViewType ViewTypeFor',
       '    return i;\n}\nVkImageViewType ViewTypeFor')]),
    ('16 setter: AddUsage replaces',
     [('ImageBuilder& ImageBuilder::AddUsage(VkImageUsageFlags u) { desc_.usage |= u; return *this; }',
       'ImageBuilder& ImageBuilder::AddUsage(VkImageUsageFlags u) { desc_.usage = u; return *this; }')]),
    ('16 setter: SetFormat leaves the aspect',
     [('ImageBuilder& ImageBuilder::SetFormat(VkFormat f) { desc_.format = f; desc_.aspect = AspectFromFormat(f); return *this; }',
       'ImageBuilder& ImageBuilder::SetFormat(VkFormat f) { desc_.format = f; return *this; }')]),
    ('16 refusal: 0 mip levels not refused',
     [('ImageBuilder& ImageBuilder::SetMipLevels(uint32_t n) { if (n == 0u) {', 'ImageBuilder& ImageBuilder::SetMipLevels(uint32_t n) { if (false) {')]),
    ('16 refusal: a family named twice not refused',
     [('ImageBuilder& ImageBuilder::AddQueueFamily(uint32_t i) {\n    if (std::find(desc_.queueFamilies.begin(), desc_.queueFamilies.end(), i) != desc_.queueFamilies.end()) {',
       'ImageBuilder& ImageBuilder::AddQueueFamily(uint32_t i) {\n    if (false) {')]),
    ('16 refusal: the bad extent stored anyway',
     [('ImageBuilder& ImageBuilder::SetExtent(uint32_t w, uint32_t h, uint32_t dep) {\n',
       'ImageBuilder& ImageBuilder::SetExtent(uint32_t w, uint32_t h, uint32_t dep) {\n    desc_.extent = {w, h}; desc_.depth = dep;\n')]),

    # ---- Step 17: the view described
    ('17 view type: the one asked for ignored',
     [('    if (d.viewType != VK_IMAGE_VIEW_TYPE_MAX_ENUM) return d.viewType;\n', '')]),
    ('17 view type: 1D with layers not an array',
     [('    if (d.type == VK_IMAGE_TYPE_1D) return d.arrayLayers > 1u ? VK_IMAGE_VIEW_TYPE_1D_ARRAY : VK_IMAGE_VIEW_TYPE_1D;',
       '    if (d.type == VK_IMAGE_TYPE_1D) return VK_IMAGE_VIEW_TYPE_1D;')]),
    ('17 view type: a cube without the flag',
     [('if ((d.flags & VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT) && d.arrayLayers >= 6u && d.arrayLayers % 6u == 0u)',
       'if (d.arrayLayers >= 6u && d.arrayLayers % 6u == 0u)')]),
    ('17 view: one layer only',
     [('    v.subresourceRange = {d.aspect, 0u, d.mipLevels, 0u, d.arrayLayers};', '    v.subresourceRange = {d.aspect, 0u, d.mipLevels, 0u, 1u};')]),
    ('17 view: components not copied',
     [('    v.format = d.format; v.components = d.components;', '    v.format = d.format;')]),

    # ---- Step 18: an image's memory
    ('18 shape: tiling ignored',
     [('    if (tiling == VK_IMAGE_TILING_LINEAR || granularity <= 1u) return MemoryShape{req.size, req.alignment};',
       '    if (granularity <= 1u) return MemoryShape{req.size, req.alignment};')]),
    ('18 shape: a granularity of exactly 1 only (passes)',
     [('    if (tiling == VK_IMAGE_TILING_LINEAR || granularity <= 1u) return MemoryShape{req.size, req.alignment};',
       '    if (tiling == VK_IMAGE_TILING_LINEAR || granularity == 1u) return MemoryShape{req.size, req.alignment};')]),
    ('18 shape: size not rounded up',
     [('    return MemoryShape{(req.size + granularity - 1u) / granularity * granularity, alignment};',
       '    return MemoryShape{req.size, alignment};')]),
    ('18 shape: alignment the page alone',
     [('    const VkDeviceSize alignment = std::max(req.alignment, granularity);', '    const VkDeviceSize alignment = granularity;')]),

    # ---- Step 19: an image, for real
    ('19 bind: at offset 0',
     [('vkBindImageMemory(device.Handle(), handle, a->memory, a->offset); r < 0)', 'vkBindImageMemory(device.Handle(), handle, a->memory, 0u); r < 0)')]),
    ('19 destructor: memory not given back',
     [('Image::~Image() { view_.Reset(); image_.Reset(); if (allocator_) allocator_->Free(allocation_); }',
       'Image::~Image() { view_.Reset(); image_.Reset(); }')]),
    ('19 move: source keeps its allocator',
     [('samples_(o.samples_), borrowed_(o.borrowed_) { o.allocator_ = nullptr; o.allocation_ = {}; }',
       'samples_(o.samples_), borrowed_(o.borrowed_) { }')]),
    ('19 move assignment: the old memory not given back',
     [('    if (this != &o) { view_.Reset(); image_.Reset(); if (allocator_) allocator_->Free(allocation_);\n        image_ = std::move(o.image_);',
       '    if (this != &o) { view_.Reset(); image_.Reset();\n        image_ = std::move(o.image_);')]),
    ('19 move: the extent not taken',
     [('format_(o.format_), extent_(o.extent_), usage_(o.usage_), samples_(o.samples_), borrowed_(o.borrowed_) { o.allocator_',
       'format_(o.format_), usage_(o.usage_), samples_(o.samples_), borrowed_(o.borrowed_) { o.allocator_')]),
    ('19 build: CUBE_ARRAY not refused',
     [('    if (ImageUsageAllowsView(desc_.usage) && ViewTypeFor(desc_) == VK_IMAGE_VIEW_TYPE_CUBE_ARRAY && !device.EnabledFeatures().imageCubeArray) {',
       '    if (false) {')]),

    # ---- Step 20: a borrowed image
    ('20 wrap: the borrowed image destroyed',
     [('UniqueHandle<VkImage, ImageDeleter>(existing, ImageDeleter{device.Handle(), true});',
       'UniqueHandle<VkImage, ImageDeleter>(existing, ImageDeleter{device.Handle(), false});')]),
    ('20 wrap: not marked borrowed',
     [('out.samples_ = desc.samples; out.borrowed_ = true;', 'out.samples_ = desc.samples;')]),
    ('20 wrap: no view',
     [('    VkImageView view = VK_NULL_HANDLE;\n    if (ImageUsageAllowsView(desc.usage))\n    if (const VkResult r',
       '    VkImageView view = VK_NULL_HANDLE;\n    if (false)\n    if (const VkResult r')]),

    # ---- Step 21: two rows, two setters
    ('21 setter: SetImageCubeArray sets samplerAnisotropy',
     [('DeviceBuilder& DeviceBuilder::SetImageCubeArray(bool e) { desc_.features.imageCubeArray = e; return *this; }',
       'DeviceBuilder& DeviceBuilder::SetImageCubeArray(bool e) { desc_.features.samplerAnisotropy = e; return *this; }')]),
    ('21 row: imageCubeArray never enabled',
     [('    e10.features.imageCubeArray = want.imageCubeArray;\n', '')]),
    ('21 row: samplerAnisotropy never enabled',
     [('    e10.features.samplerAnisotropy = want.samplerAnisotropy;\n', '')]),
    # The reference copies the request into EnabledFeatures before it reports what was enabled, so deleting its report
    # line changes nothing there: this one passes in the reference by its own structure. A learner's missing row (one
    # row both enables and reports, Lesson 23's table) is what the two "never enabled" mutations above model.
    ('21 row: samplerAnisotropy not reported',
     [('    out.enabledFeatures_.samplerAnisotropy = e10.features.samplerAnisotropy == VK_TRUE;\n', '')]),

    # ---- Step 22: the sampler described
    ('22 sampler: the two filters swapped',
     [('    i.magFilter = ToVk(d.magFilter); i.minFilter = ToVk(d.minFilter);', '    i.magFilter = ToVk(d.minFilter); i.minFilter = ToVk(d.magFilter);')]),
    ('22 sampler: flags not copied (passes)',
     [('i.pNext = LinkExtensionStructs(d.extensionStructs); i.flags = d.flags;\n    i.magFilter', 'i.pNext = LinkExtensionStructs(d.extensionStructs);\n    i.magFilter')]),
    ('22 rules: W checked too',
     [('    if (!Clamps(d.addressU) || !Clamps(d.addressV)) p.push_back(', '    if (!Clamps(d.addressU) || !Clamps(d.addressV) || !Clamps(d.addressW)) p.push_back(')]),
    ('22 rules: asked with normalised coordinates too',
     [('    std::vector<std::string> p;\n    if (!d.unnormalizedCoordinates) return p;\n', '    std::vector<std::string> p;\n')]),
    ('22 setter: SetAddressMode sets U alone',
     [('SamplerBuilder& SamplerBuilder::SetAddressMode(AddressMode m) { desc_.addressU = desc_.addressV = desc_.addressW = m; return *this; }',
       'SamplerBuilder& SamplerBuilder::SetAddressMode(AddressMode m) { desc_.addressU = m; return *this; }')]),
    ('22 refusal: an upside-down LOD range stored',
     [('SamplerBuilder& SamplerBuilder::SetLodRange(float mn, float mx) { if (mn > mx) {', 'SamplerBuilder& SamplerBuilder::SetLodRange(float mn, float mx) { if (false) {')]),

    # ---- Step 23: what a sampler needs of the device
    ('23 support: the feature not checked',
     [('    if (!on.samplerAnisotropy)\n        p.push_back(std::string("an anisotropy of ")', '    if (false)\n        p.push_back(std::string("an anisotropy of ")')]),
    ('23 support: the limit itself refused',
     [('    if (d.maxAnisotropy > limits.maxSamplerAnisotropy) {', '    if (d.maxAnisotropy >= limits.maxSamplerAnisotropy) {')]),
    ('23 support: anisotropy 1 asks for the feature',
     [('    if (d.maxAnisotropy <= 1.0f) return p;\n    char a[32];', '    char a[32];')]),

    # ---- Step 24: a sampler, for real
    ('24 build: the rules not asked',
     [('    if (const auto problems = ValidateSampler(desc_); !problems.empty()) {', '    if (const auto problems = std::vector<std::string>{}; !problems.empty()) {')]),
    ('24 build: the device not asked',
     [('    if (const auto missing = MissingSamplerSupport(desc_, device.EnabledFeatures(), device.Properties().limits); !missing.empty()) {   // Lesson 26',
       '    if (const auto missing = std::vector<std::string>{}; !missing.empty()) {')]),
    # (24, the two checks swapped whole, error codes and all: built from refimpl's text after this list, as SWAP below)

    # ---- Step 25: one memory barrier, and one on a buffer's bytes. RecordMemoryBarrier's lines, made unique by what
    # comes before or after them (MakeBufferBarrier has the same two mask lines).
    ('25 memory barrier: nothing recorded',
     [(MEM_END, MEM_END.replace('    vkCmdPipelineBarrier2(commandBuffer, &dependency);\n', '    (void)dependency;\n'))]),
    ('25 memory barrier: source access dropped',
     [(MEM_MASKS, MEM_MASKS.replace('barrier.srcAccessMask = srcAccess;', 'barrier.srcAccessMask = VK_ACCESS_2_NONE;'))]),
    ('25 memory barrier: destination access dropped',
     [(MEM_MASKS, MEM_MASKS.replace('barrier.dstAccessMask = dstAccess;', 'barrier.dstAccessMask = VK_ACCESS_2_NONE;'))]),
    ('25 memory barrier: source stage NONE',
     [(MEM_MASKS, MEM_MASKS.replace('barrier.srcStageMask = srcStage;', 'barrier.srcStageMask = VK_PIPELINE_STAGE_2_NONE;'))]),
    ('25 memory barrier: destination stage NONE',
     [(MEM_MASKS, MEM_MASKS.replace('barrier.dstStageMask = dstStage;', 'barrier.dstStageMask = VK_PIPELINE_STAGE_2_NONE;'))]),
    ('25 memory barrier: the halves swapped',
     [(MEM_MASKS, MEM_MASKS.replace('    barrier.srcStageMask = srcStage; barrier.srcAccessMask = srcAccess;\n    barrier.dstStageMask = dstStage; barrier.dstAccessMask = dstAccess;',
                                    '    barrier.srcStageMask = dstStage; barrier.srcAccessMask = dstAccess;\n    barrier.dstStageMask = srcStage; barrier.dstAccessMask = srcAccess;'))]),
    ('25 memory barrier: a dependency flag set',
     [(MEM_END, MEM_END.replace('    vkCmdPipelineBarrier2(commandBuffer, &dependency);\n',
                                '    dependency.dependencyFlags = VK_DEPENDENCY_BY_REGION_BIT;\n    vkCmdPipelineBarrier2(commandBuffer, &dependency);\n'))]),
    ('25 buffer barrier: on the wrong bytes (offset + 32, half the size)',
     [('    barrier.buffer = buffer; barrier.offset = offset; barrier.size = size;',
       '    barrier.buffer = buffer; barrier.offset = offset + 32u; barrier.size = size / 2u;')]),

    # ---- Step 26: reading an image back
    ('26 read-back: the image not moved back',
     [('        if (move) TransitionImage(cb, image, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, layout);\n', '')]),
    ('26 read-back: the image not moved to TRANSFER_SRC',
     [('        if (move) TransitionImage(cb, image, VK_IMAGE_ASPECT_COLOR_BIT, layout, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);\n', '')]),
    ('26 read-back: moved even from TRANSFER_SRC (passes)',
     [('    const bool move = layout != VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;\n    auto ran = ImmediateSubmit(device, pool, [&](VkCommandBuffer cb) {\n        if (move) TransitionImage',
       '    const bool move = true;\n    auto ran = ImmediateSubmit(device, pool, [&](VkCommandBuffer cb) {\n        if (move) TransitionImage')]),
    ('26 read-back: one row copied',
     [('        region.imageExtent = {extent.width, extent.height, 1u};\n        vkCmdCopyImageToBuffer(cb, image,',
       '        region.imageExtent = {extent.width, 1u, 1u};\n        vkCmdCopyImageToBuffer(cb, image,')]),
    ('26 read-back: the buffer without TRANSFER_DST',
     [('    auto staging = BufferBuilder().SetSize(size).AddUsage(VK_BUFFER_USAGE_TRANSFER_DST_BIT).SetMemory(MemoryUsage::HostCached)',
       '    auto staging = BufferBuilder().SetSize(size).AddUsage(VK_BUFFER_USAGE_TRANSFER_SRC_BIT).SetMemory(MemoryUsage::HostCached)')]),
    ('26 read-back: no host-read barrier (passes)',
     [('        if (move) TransitionImage(cb, image, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, layout);\n        RecordHostReadBarrier(cb, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);\n',
       '        if (move) TransitionImage(cb, image, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, layout);\n')]),
    ('26 read-back: no invalidate (passes)',
     [('    if (auto fresh = staging->Invalidate(); !fresh) return fresh.GetError();\n    std::vector<std::byte> bytes(size);',
       '    std::vector<std::byte> bytes(size);')]),
]
# 24: which of Build's two checks comes first. Each block is taken whole from refimpl.cpp (its error code with it) and the
# two are swapped. (13 November's first run swapped only the lists, leaving the codes behind: a different mistake, caught.)
_va = SRC.index('    if (const auto problems = ValidateSampler(desc_); !problems.empty()) {')
_ms = SRC.index('    if (const auto missing = MissingSamplerSupport(desc_, device.EnabledFeatures(), device.Properties().limits); !missing.empty()) {')
_end = SRC.index('    return Sampler::Create(device, desc_);', _ms)
SWAP = SRC[_va:_ms] + SRC[_ms:_end]
M.append(('24 build: the two checks swapped whole (passes)', [(SWAP, SRC[_ms:_end] + SRC[_va:_ms])]))
# Step 19's given depth target (Resources/DepthTarget.hpp, a header the course gives): its SetAspect(DEPTH) taken out.
DEPTH_HPP = 'include/Resources/DepthTarget.hpp'
HDR = {'19 given: DepthTarget without SetAspect(DEPTH)':
       (DEPTH_HPP, [('                    .SetAspect(VK_IMAGE_ASPECT_DEPTH_BIT)               // after SetFormat, which gives a combined format both\n', '')])}
M += [(name, pairs) for name, (_, pairs) in HDR.items()]
for name, pairs in M:
    text = (C / 'frg' / HDR[name][0]).read_text(encoding='utf-8') if name in HDR else SRC
    for a, b in pairs: assert text.count(a) == 1, (name, text.count(a), a[:60])
if os.environ.get('DRYRUN'):
    print(f'{len(M)} mutations: every search string found exactly once'); sys.exit(0)
W = Path(tempfile.mkdtemp(prefix='mut26-'))
shutil.copytree(C / 'frg', W / 'frg', ignore=shutil.ignore_patterns('build'))
for d in ('lessons', 'apps', 'progress'): (W / d).mkdir()
shutil.copytree(C / 'tools' / 'course', W / 'tools' / 'course')
for f in (C / 'lessons').glob('*.html'): (W / 'lessons' / f.name).touch()
for f in (W / 'frg' / 'src').rglob('*.cpp'): f.unlink()
for f in (H / 'include').rglob('*.hpp'):                       # the reference's headers, its templates written in
    (W / 'frg' / 'include' / f.relative_to(H / 'include')).parent.mkdir(parents=True, exist_ok=True)
    shutil.copy(f, W / 'frg' / 'include' / f.relative_to(H / 'include'))
KEPT = {rel: (W / 'frg' / rel).read_text(encoding='utf-8') for rel, _ in HDR.values()}
# As from a Windows prompt: Git's Unix folders off PATH, or `find` and `sort` in the .bat resolve to the Unix tools.
PATH = [p for p in os.environ['PATH'].split(os.pathsep)
        if not any(s in p.lower().replace('\\', '/') + '/' for s in ('/git/usr/', '/git/mingw64/', '/git/bin/'))]
env = {**os.environ, 'PATH': os.pathsep.join(PATH), 'FRG_NO_RECORD': '1'}


def run(ref, headers={}):
    (W / 'frg' / 'src' / 'Reference.cpp').write_text(ref, encoding='utf-8')
    for rel, text in KEPT.items(): (W / 'frg' / rel).write_text(headers.get(rel, text), encoding='utf-8')
    p = subprocess.Popen(['cmd', '/c', str(W / 'frg' / 'TestEngine.bat'), '26'], cwd=W / 'frg', stdout=subprocess.PIPE,
                         stderr=subprocess.STDOUT, text=True, errors='replace', env=env)
    stopped = False
    try:
        out, _ = p.communicate(timeout=LIMIT)
    except subprocess.TimeoutExpired:
        subprocess.run(['taskkill', '/T', '/F', '/PID', str(p.pid)], capture_output=True)   # the run and every process it started
        stopped = True
        out, _ = p.communicate()
    lines = out.splitlines()
    failed = [l.strip() for l in lines if l.startswith('  FAILED') or l.startswith('  CRASHED')]
    if 'BUILD FAILED' in lines:      # cl's first error, without its folder: "file(line): error Cnnnn: ..."
        err = next((re.sub(r'^.*\\frg\\', '', l.strip()) for l in lines if re.search(r'error C\d', l)), 'see build.log')
        return 'NOT BUILT', 'BUILD FAILED', [err[:200]], lines
    passing = next((l.strip() for l in lines if re.match(r'^\s+\d+ of \d+ passing', l)), 'no summary')
    if passing == 'no summary' and any('they crashed' in l for l in lines):   # the whole run died: TestEngine.bat says so
        return 'CAUGHT', 'the run crashed, no summary', failed, lines
    if stopped: passing = f'stopped with taskkill after {LIMIT} s; {passing}'
    verdict = 'CAUGHT' if failed else 'WAITS' if any('waiting for functions' in l for l in lines) else \
              'MISSED' if passing != 'no summary' else 'NO COUNT'
    return verdict, passing.split('.')[0], failed, lines


ONLY = os.environ.get('ONLY', '')
k, n = (int(x) for x in os.environ.get('PART', '1/1').split('/'))
JOBS = [(name, pairs) for i, (name, pairs) in enumerate(M) if i % n == k - 1 and (not ONLY or name in ONLY.split('|'))]
if k == 1:
    v, p, f, _ = run(SRC)
    print(f'{"unchanged":56s} {p}  {f}', flush=True)
for name, pairs in JOBS:
    rel = HDR[name][0] if name in HDR else None
    text = KEPT[rel] if rel else SRC
    for a, b in pairs: text = text.replace(a, b)
    v, p, f, lines = run(SRC, {rel: text}) if rel else run(text)
    print(f'{name:56s} {v} {p}  {f}', flush=True)
    show = '.' if v == 'NO COUNT' else r'they crashed' if p.startswith('the run crashed') else r'(?i)crash|exception|violation|0xc0'
    show = os.environ.get('SHOW') or show   # SHOW='regex': the output lines to print under each mutation instead
    for l in lines:
        if re.search(show, l) and not l.startswith('  FAILED') and not l.startswith('  CRASHED'):
            print(f'    | {l.strip()}', flush=True)
shutil.rmtree(W, ignore_errors=True)
