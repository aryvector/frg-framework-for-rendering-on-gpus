# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 48's mutations: each one change to the reference engine's Lesson 48 code; Test48ImageViews.cpp must catch every one
not marked "(passes)".
    python3 mutations.py COURSE > mutations.out
The tests (TestMain, TestCraft, Test48ImageViews) are compiled once, before the loop; refimpl.cpp is compiled as
lessonkit/fastref.py's pieces, so a mutation recompiles only the piece it changed, then everything is linked and run.
The flags are the earlier runner's. ONLY='name|name' runs only those (with "unchanged"); DRYRUN=1 only counts the
search strings (python3 /home/you/frgtools/mutcheck.py 48 does the same without running anything).
Each name starts with the build step whose rule it breaks (FRG edition, 13 November 2026); the first forty-three are the
earlier edition's, renamed.
A name ending "(passes)" breaks a rule no test of this lesson can see: the page says "checked only by reading it", and
the run shows that the tests pass."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path
sys.path.insert(0, 'MAINTAINERS/lessonkit')
import fastref

C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
REF = (H / 'refimpl.cpp').read_text()
M = [
    # ---- the earlier edition's forty-three, renamed with their step
    ('09 mip: depth not halved', 'return VkExtent3D{half(e.width), half(e.height), half(e.depth)};', 'return VkExtent3D{half(e.width), half(e.height), e.depth};'),
    ('09 mip: no floor of 1', 'std::max(1u, v >> level)', '(v >> level)'),
    ('09 mip: no guard at 32', 'return level >= 32u ? 1u : std::max(1u, v >> level);', 'return std::max(1u, v >> (level & 31u));'),
    ('09 extent: depth lost', 'return VkExtent3D{d.extent.width, d.extent.height, d.depth};', 'return VkExtent3D{d.extent.width, d.extent.height, 1u};'),
    ('10 table: 2D of 3D refused', 'case VK_IMAGE_VIEW_TYPE_2D_ARRAY: return i == VK_IMAGE_TYPE_2D || i == VK_IMAGE_TYPE_3D;', 'case VK_IMAGE_VIEW_TYPE_2D_ARRAY: return i == VK_IMAGE_TYPE_2D;'),
    ('10 table: 1D of anything', 'case VK_IMAGE_VIEW_TYPE_1D_ARRAY: return i == VK_IMAGE_TYPE_1D;', 'case VK_IMAGE_VIEW_TYPE_1D_ARRAY: return true;'),
    ('10 cube flag not checked', 'if (cube && (image.flags & VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT) == 0u)', 'if (false)'),
    ('10 cube array feature not checked', 'if (view.type == VK_IMAGE_VIEW_TYPE_CUBE_ARRAY && !enabled.imageCubeArray)', 'if (false)'),
    ('10 slices flag not checked', 'if (slices && (image.flags & VK_IMAGE_CREATE_2D_ARRAY_COMPATIBLE_BIT) == 0u)', 'if (false)'),
    ('10 06723 and 06728 swapped', '(view.type == VK_IMAGE_VIEW_TYPE_2D_ARRAY ? "06723)" : "06728)")', '(view.type == VK_IMAGE_VIEW_TYPE_2D_ARRAY ? "06728)" : "06723)")'),
    ('10 first level not checked', 'if (r.baseMipLevel >= image.mipLevels)', 'if (false)'),
    ('10 01720 not checked', '    if (r.levelCount == 0u)\n        p.push_back("the view sees no mip levels', '    if (false)\n        p.push_back("the view sees no mip levels'),
    ('10 01718 on the worked-out count', 'if (r.levelCount != VK_REMAINING_MIP_LEVELS && r.levelCount != 0u && r.baseMipLevel + r.levelCount > image.mipLevels)', 'if (const uint32_t n = r.levelCount == VK_REMAINING_MIP_LEVELS ? (r.baseMipLevel < image.mipLevels ? image.mipLevels - r.baseMipLevel : 0u) : r.levelCount; n == 0u ? r.levelCount == VK_REMAINING_MIP_LEVELS : r.baseMipLevel + n > image.mipLevels)'),
    ('10 04970 on the worked-out count', 'if (slices && r.levelCount != 1u)', 'if (slices && r.levelCount != VK_REMAINING_MIP_LEVELS && r.levelCount != 1u)'),
    ('10 06725 on the worked-out count', 'if (r.layerCount != VK_REMAINING_ARRAY_LAYERS && (r.layerCount == 0u || r.baseArrayLayer + r.layerCount > have))', 'if (layers == 0u || r.baseArrayLayer + layers > have)'),
    ('10 01004 for a CUBE too', 'if (view.type == VK_IMAGE_VIEW_TYPE_CUBE_ARRAY && !enabled.imageCubeArray)', 'if (cube && !enabled.imageCubeArray)'),
    ('10 04972: 2D_ARRAY refused', 'if (image.samples != VK_SAMPLE_COUNT_1_BIT && view.type != VK_IMAGE_VIEW_TYPE_2D && view.type != VK_IMAGE_VIEW_TYPE_2D_ARRAY)', 'if (image.samples != VK_SAMPLE_COUNT_1_BIT && view.type != VK_IMAGE_VIEW_TYPE_2D)'),
    ('10 CUBE_ARRAY: 0 remaining refused', 'if (view.type == VK_IMAGE_VIEW_TYPE_CUBE_ARRAY && layers % 6u != 0u)', 'if (view.type == VK_IMAGE_VIEW_TYPE_CUBE_ARRAY && (layers == 0u || layers % 6u != 0u))'),
    ('10 image type names swapped', 'return t == VK_IMAGE_TYPE_1D ? "1D" : t == VK_IMAGE_TYPE_2D ? "2D" : t == VK_IMAGE_TYPE_3D ? "3D" : "unknown";', 'return t == VK_IMAGE_TYPE_1D ? "1D" : t == VK_IMAGE_TYPE_2D ? "3D" : t == VK_IMAGE_TYPE_3D ? "2D" : "unknown";'),
    ('10 range: last is first + count', 'std::string Range(uint32_t first, uint32_t count) { return std::to_string(first) + " to " + std::to_string(first + count - 1u); }', 'std::string Range(uint32_t first, uint32_t count) { return std::to_string(first) + " to " + std::to_string(first + count); }'),
    ('12 refusal: no count of rules', 'std::to_string(problems.size()) + (problems.size() == 1u ? " rule:" : " rules:");', 'std::string("some") + " rules:";'),
    ('12 refusal: no debug name', '(view.debugName.empty() ? std::string() : " \'" + view.debugName + "\'")', 'std::string()'),
    ('09 the file category: refusal logged without it', '        LogError() << LogCategoryName{"Image"} << e << End();\n        return e;\n    }\n    const VkImageViewCreateInfo info', '        LogError() << e << End();\n        return e;\n    }\n    const VkImageViewCreateInfo info'),
    ('10 slices: one level not checked', 'if (slices && r.levelCount != 1u)', 'if (false)'),
    ('10 slices counted at level 0', 'MipExtent(ExtentOf(image), r.baseMipLevel).depth : image.arrayLayers', 'image.depth : image.arrayLayers'),
    ('10 slices: as layers', 'const bool asSlices = slices && (image.flags & VK_IMAGE_CREATE_2D_ARRAY_COMPATIBLE_BIT) != 0u;', 'const bool asSlices = false;'),
    ('10 last layer: off by one', 'r.baseArrayLayer + r.layerCount > have))', 'r.baseArrayLayer + r.layerCount > have + 1u))'),
    ('10 remaining layers taken as 1', 'const uint32_t layers = r.layerCount == VK_REMAINING_ARRAY_LAYERS ? (r.baseArrayLayer < have ? have - r.baseArrayLayer : 0u) : r.layerCount;', 'const uint32_t layers = r.layerCount == VK_REMAINING_ARRAY_LAYERS ? 1u : r.layerCount;'),
    ('10 1D/2D/3D one layer not checked', 'if ((view.type == VK_IMAGE_VIEW_TYPE_1D || view.type == VK_IMAGE_VIEW_TYPE_2D || view.type == VK_IMAGE_VIEW_TYPE_3D) && layers != 1u)', 'if (false)'),
    ('10 cube: any count', 'if (view.type == VK_IMAGE_VIEW_TYPE_CUBE && layers != 6u)', 'if (false)'),
    ('10 cube array: multiple of 6 not checked', 'if (view.type == VK_IMAGE_VIEW_TYPE_CUBE_ARRAY && layers % 6u != 0u)', 'if (false)'),
    ('10 remaining VUIDs not told apart', '(remaining ? " (VUID-VkImageViewCreateInfo-viewType-02962)" : " (VUID-VkImageViewCreateInfo-viewType-02960)")', '" (VUID-VkImageViewCreateInfo-viewType-02960)"'),
    ('10 samples not checked', 'if (image.samples != VK_SAMPLE_COUNT_1_BIT && view.type != VK_IMAGE_VIEW_TYPE_2D && view.type != VK_IMAGE_VIEW_TYPE_2D_ARRAY)', 'if (false)'),
    ('10 mutable format ignored', 'view.format != image.format && (image.flags & VK_IMAGE_CREATE_MUTABLE_FORMAT_BIT) == 0u', 'view.format != image.format'),
    ('11 info: UNDEFINED kept', 'i.format = view.format == VK_FORMAT_UNDEFINED ? imageDesc.format : view.format;', 'i.format = view.format;'),
    ('11 info: swizzle lost', 'i.components = view.components;', 'i.components = {};'),
    ('11 copy: depth 1', 'c.imageExtent = MipExtent(ExtentOf(image), mipLevel);', 'c.imageExtent = MipExtent({image.extent.width, image.extent.height, 1u}, mipLevel);'),
    ('11 copy: level 0 extent', 'c.imageExtent = MipExtent(ExtentOf(image), mipLevel);', 'c.imageExtent = ExtentOf(image);'),
    ('11 copy: offset dropped', 'c.bufferOffset = bufferOffset;', 'c.bufferOffset = 0u;'),
    ('11 copy: colour always', 'c.imageSubresource = {image.aspect, mipLevel, baseLayer, layerCount};', 'c.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, mipLevel, baseLayer, layerCount};'),
    ('12 view: rules not asked', 'const std::vector<std::string> problems = ImageViewProblems(imageDesc, view, device.EnabledFeatures());\n    if (!problems.empty())', 'const std::vector<std::string> problems;\n    if (!problems.empty())'),
    ('12 view: deleter destroys nothing', 'void ImageView::ViewDeleter::operator()(VkImageView h) const noexcept { if (h != VK_NULL_HANDLE && owner != VK_NULL_HANDLE) vkDestroyImageView(owner, h, nullptr); }', 'void ImageView::ViewDeleter::operator()(VkImageView h) const noexcept { (void)h; }'),
    ('12 view: logged twice', '        LogError() << LogCategoryName{"Image"} << e << End();\n        return e;\n    }\n    const VkImageViewCreateInfo info', '        LogError() << LogCategoryName{"Image"} << e << End();\n        LogError() << e << End();\n        return e;\n    }\n    const VkImageViewCreateInfo info'),
    # ---- FRG edition (13 November): one for each rule that had none
    ('10 problems: 01004 pushed before 01003', '    if (cube && (image.flags & VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT) == 0u)\n        p.push_back("a " + type + " view needs an image made with VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT (VUID-VkImageViewCreateInfo-image-01003)");\n    if (view.type == VK_IMAGE_VIEW_TYPE_CUBE_ARRAY && !enabled.imageCubeArray)\n        p.push_back("a CUBE_ARRAY view needs the imageCubeArray feature: DeviceBuilder::SetImageCubeArray(true) (VUID-VkImageViewCreateInfo-viewType-01004)");\n', '    if (view.type == VK_IMAGE_VIEW_TYPE_CUBE_ARRAY && !enabled.imageCubeArray)\n        p.push_back("a CUBE_ARRAY view needs the imageCubeArray feature: DeviceBuilder::SetImageCubeArray(true) (VUID-VkImageViewCreateInfo-viewType-01004)");\n    if (cube && (image.flags & VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT) == 0u)\n        p.push_back("a " + type + " view needs an image made with VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT (VUID-VkImageViewCreateInfo-image-01003)");\n'),
    ('10 problems: a VUID not in brackets', '" image (VUID-VkImageViewCreateInfo-subResourceRange-01021)"', '" image, VUID-VkImageViewCreateInfo-subResourceRange-01021"'),
    ('10 a first layer past the end not checked', 'if (r.baseArrayLayer >= have)', 'if (false)'),
    ('10 04974 never given', '(remaining ? " (VUID-VkImageViewCreateInfo-imageViewType-04974)" : " (VUID-VkImageViewCreateInfo-imageViewType-04973)")', '" (VUID-VkImageViewCreateInfo-imageViewType-04973)"'),
    ('12 view: a failed create not logged (passes)', 'Error e(ErrorCode::VulkanCallFailed, "vkCreateImageView", r);\n        LogError() << LogCategoryName{"Image"} << e << End();', 'Error e(ErrorCode::VulkanCallFailed, "vkCreateImageView", r);'),
    ('12 view: Handle null', 'VkImageView ImageView::Handle() const noexcept { return view_.Get(); }', 'VkImageView ImageView::Handle() const noexcept { return VK_NULL_HANDLE; }'),
    ('12 view: deleter with no guard (passes)', 'void ImageView::ViewDeleter::operator()(VkImageView h) const noexcept { if (h != VK_NULL_HANDLE && owner != VK_NULL_HANDLE) vkDestroyImageView(owner, h, nullptr); }', 'void ImageView::ViewDeleter::operator()(VkImageView h) const noexcept { vkDestroyImageView(owner, h, nullptr); }'),
    ('12 view: not named (passes)', 'if (!view.debugName.empty()) device.SetObjectName(VK_OBJECT_TYPE_IMAGE_VIEW, reinterpret_cast<uint64_t>(h), view.debugName);', ''),
]
for name, a, b in M: assert REF.count(a) == 1, (name, a[:60], REF.count(a))
if os.environ.get('DRYRUN'):
    print(f'{len(M)} mutations of refimpl.cpp: every search string found exactly once'); sys.exit(0)

W = Path(tempfile.mkdtemp())
shutil.copytree(C / 'frg' / 'include', W / 'include')
for f in (H / 'include').rglob('*.hpp'): shutil.copy(f, W / 'include' / f.relative_to(H / 'include'))
FRG = C / 'frg'
FLAGS = ['-std=c++20', '-O1', '-I', str(W / 'include'), '-I', 'third_party', '-I', 'tests', '-DFRG_HAS_SHADERC=1']
LIBS = ['-lshaderc', '-pthread', '-lvulkan']
env = {**os.environ, 'FRG_NO_RECORD': '1'}
TESTS = []                                            # compiled once: no mutation touches them
for t in ('tests/TestMain.cpp', 'tests/TestCraft.cpp', 'tests/Test48ImageViews.cpp'):
    o = W / (Path(t).stem + '.o')
    subprocess.run(['g++', *FLAGS, '-c', t, '-o', str(o)], cwd=FRG, check=True)
    TESTS.append(str(o))


def errors(text):
    return [l for l in (text or '').splitlines() if 'error' in l][:2]


def run(src):
    try:
        objs = fastref.objects(src, FLAGS, cwd=FRG)    # only the piece a mutation changed is compiled again
    except subprocess.CalledProcessError as e:
        return 'BUILD FAILED', errors((e.output or '') + (e.stderr or ''))
    b = subprocess.run(['g++', *TESTS, *objs, '-o', str(W / 't'), *LIBS], cwd=FRG, capture_output=True, text=True)
    if b.returncode: return 'BUILD FAILED', errors(b.stderr)
    try:
        r = subprocess.run([str(W / 't'), '-r=plain'], cwd=FRG, capture_output=True, text=True, env=env, timeout=600)
    except subprocess.TimeoutExpired:
        return 'TIMED OUT after 600 s', ['(timed out)']
    lines = r.stdout.splitlines()
    passing = next((l.strip() for l in lines if re.match(r'^\s+\d+ of \d+ passing', l)), '?')
    return passing, [l.strip() for l in lines if l.strip().startswith(('FAILED', 'CRASHED'))]


p, f = run(REF)
print(f'{"unchanged":56s} {p.split(".")[0]}  {f}', flush=True)
ONLY = os.environ.get('ONLY', '')
for name, a, b in M:
    if ONLY and name not in ONLY.split('|'): continue
    p, f = run(REF.replace(a, b))
    print(f'{name:56s} {"CAUGHT" if f else "MISSED"} {p.split(".")[0]}  {f}', flush=True)
shutil.rmtree(W)
shutil.rmtree(fastref.CACHE / 'obj' / fastref._sha(' '.join(FLAGS) + '|' + str(FRG)), ignore_errors=True)   # this run's objects
print('(Every "(passes)" mutation breaks a rule no test of this lesson can reach: the page says "checked only by reading it" for each.)')
