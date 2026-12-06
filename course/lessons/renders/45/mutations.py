# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 45's mutations: each one change to the reference engine's Lesson 45 code; Test45Multisample.cpp must catch
every one not marked "(passes)".
    python3 mutations.py COURSE > mutations.out
Each mutation edits refimpl.cpp and runs ./TestEngine.sh 45 in a copy of the course's frg/ whose only sources are
refimpl.cpp's pieces (lessonkit/fastref.py): the tests, TestMain and every piece a mutation did not touch are compiled
once and reused, so a mutation recompiles one piece. ONLY='name|name' runs only those (a name that matches none runs
only "unchanged"). A mutation is a list of (search, replace) pairs; each search string must occur exactly once in
refimpl.cpp (python3 /home/you/frgtools/mutcheck.py 45 counts them without running anything).
The mutations are grouped by the build step whose rules they break (FRG edition, 13 November 2026), each name starting
with the step's number. Twenty-two are the earlier edition's (its mutations.py and mutations2.py, now one runner; their
search strings unchanged); the others add one for each rule that had none.
A name ending "(passes)" breaks a rule no test of this lesson can see on the course's GPU: the page says "checked only
by reading it", and the run shows that the tests pass.
Note: the refimpl's GraphicsPipelineBuilder::Build has MissingDeviceFeatures' rules written out (an earlier lesson's
function may not call a later one's), so "10 build: ..." mutates that copy; the learner's Build calls the function."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path
sys.path.insert(0, 'MAINTAINERS/lessonkit')
import fastref

C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
SRC = (H / 'refimpl.cpp').read_text()
M = [
    # ---- Step 9: two rows and two setters
    ('9 setter: SetAlphaToOne stores nothing', [
        ('DeviceBuilder& DeviceBuilder::SetAlphaToOne(bool e) { desc_.features.alphaToOne = e; return *this; }',
         'DeviceBuilder& DeviceBuilder::SetAlphaToOne(bool e) { (void)e; return *this; }')]),
    ('9 row: sampleRateShading never enabled', [
        ('    e10.features.sampleRateShading = want.sampleRateShading;\n', '')]),
    ('9 row: the name misspelt (passes)', [
        ('need(want.sampleRateShading, h10.sampleRateShading, "sampleRateShading");',
         'need(want.sampleRateShading, h10.sampleRateShading, "sampleRateShadin");')]),
    # ---- Step 10: the two rules in MissingDeviceFeatures
    ('10 rules: sample shading not checked', [
        ('    if (desc.multisample.sampleShadingEnable && !on.sampleRateShading)                 // Lesson 45\n',
         '    if (false)\n')]),
    ('10 rules: alpha to one not checked', [
        ('    if (desc.multisample.alphaToOneEnable && !on.alphaToOne)\n        missing.push_back',
         '    if (false)\n        missing.push_back')]),
    ('10 rules: alpha to one checked only when sample shading is fine', [
        ('        missing.push_back("sample shading needs the sampleRateShading feature: DeviceBuilder::SetSampleRateShading(true)");\n'
         '    if (desc.multisample.alphaToOneEnable',
         '        missing.push_back("sample shading needs the sampleRateShading feature: DeviceBuilder::SetSampleRateShading(true)");\n'
         '    else if (desc.multisample.alphaToOneEnable')]),
    ('10 build: sample shading not refused by Build', [
        ('        if (desc_.multisample.sampleShadingEnable && !on.sampleRateShading)            // Lesson 45\n',
         '        if (false)\n')]),
    # ---- Step 11: the limits
    ('11 limits: the 1.2 structure not chained', [
        ('    p.pNext = &p12;\n    vkGetPhysicalDeviceProperties2(physical, &p);', '    vkGetPhysicalDeviceProperties2(physical, &p);')]),
    ('11 limits: depth read from the colour count (passes)', [
        ('    out.depth = p.properties.limits.framebufferDepthSampleCounts;',
         '    out.depth = p.properties.limits.framebufferColorSampleCounts;')]),
    ('11 limits: integer read from the colour count', [
        ('    out.integerColor = p12.framebufferIntegerColorSampleCounts;',
         '    out.integerColor = p.properties.limits.framebufferColorSampleCounts;')]),
    ('11 limits: independentResolveNone read from independentResolve (passes)', [
        ('    out.independentResolveNone = p12.independentResolveNone == VK_TRUE;',
         '    out.independentResolveNone = p12.independentResolve == VK_TRUE;')]),
    # ---- Step 12: the highest count, the common counts, integer formats
    ('12 highest: atMost ignored', [
        ('if (bit <= uint32_t(atMost) && (allowed & bit) != 0u)', 'if ((allowed & bit) != 0u)')]),
    ('12 highest: 0 when nothing fits', [
        ('return VkSampleCountFlagBits(bit);\n    return VK_SAMPLE_COUNT_1_BIT;', 'return VkSampleCountFlagBits(bit);\n    return VkSampleCountFlagBits(0);')]),
    ('12 common: OR, not AND', [
        ('    for (const VkSampleCountFlags c : counts) all &= c;', '    for (const VkSampleCountFlags c : counts) all |= c;')]),
    ('12 common: a union from 0', [
        ('    VkSampleCountFlags all = ~VkSampleCountFlags(0);\n    for (const VkSampleCountFlags c : counts) all &= c;',
         '    VkSampleCountFlags all = 0;\n    for (const VkSampleCountFlags c : counts) all |= c;')]),
    ('12 common: the last only', [
        ('    for (const VkSampleCountFlags c : counts) all &= c;', '    for (const VkSampleCountFlags c : counts) all = c;')]),
    ('12 integer: depth and stencil formats not excluded', [
        ('    if ((AspectFromFormat(format) & (VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT)) != 0u) return false;\n    std::string_view name',
         '    std::string_view name')]),
    ('12 integer: _PACK not cut', [
        ('    if (const size_t pack = name.rfind("_PACK"); pack != std::string_view::npos) name = name.substr(0, pack);\n', '')]),
    # ---- Step 13: one format's counts, and the choice
    ('13 counts: asked with linear tiling', [
        ('vkGetPhysicalDeviceImageFormatProperties(physical, format, VK_IMAGE_TYPE_2D, VK_IMAGE_TILING_OPTIMAL, usage, 0u, &p);',
         'vkGetPhysicalDeviceImageFormatProperties(physical, format, VK_IMAGE_TYPE_2D, VK_IMAGE_TILING_LINEAR, usage, 0u, &p);')]),
    ('13 counts: FORMAT_NOT_SUPPORTED not told apart', [
        ('    if (r == VK_ERROR_FORMAT_NOT_SUPPORTED)\n        return Error(ErrorCode::NotSupported',
         '    if (false)\n        return Error(ErrorCode::NotSupported')]),
    ('13 counts: any other failure given as no counts (passes)', [
        ('    if (r < 0) return Error(ErrorCode::VulkanCallFailed, "vkGetPhysicalDeviceImageFormatProperties", r);',
         '    if (r < 0) return VkSampleCountFlags(0u);')]),
    ('13 choose: no attachments not refused', [
        ('    if (attachments.empty()) return Error(ErrorCode::InvalidArgument, "no attachments to choose a sample count for");\n', '')]),
    ('13 choose: colour usage for a depth format', [
        ('depthStencil ? VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT : VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT',
         'VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT')]),
    ('13 choose: depth-stencil usage only for a format with depth', [
        ('        const bool depthStencil = (AspectFromFormat(f) & (VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT)) != 0u;\n        auto counts',
         '        const bool depthStencil = (AspectFromFormat(f) & VK_IMAGE_ASPECT_DEPTH_BIT) != 0u;\n        auto counts')]),
    ('13 choose: a refused attachment skipped', [
        ('        if (!counts) return counts.GetError();\n        each.push_back(*counts);',
         '        if (!counts) continue;\n        each.push_back(*counts);')]),
    ('13 choose: wanted ignored', [
        ('    return HighestSampleCount(CommonSampleCounts(each), wanted);',
         '    return HighestSampleCount(CommonSampleCounts(each), VK_SAMPLE_COUNT_64_BIT);')]),
    # ---- Step 14: the resolve rules
    ('14 resolve: NONE not exempt', [
        ('    if (d.mode == VK_RESOLVE_MODE_NONE) return out;\n', '')]),
    ('14 resolve: no 06861', [
        ('    if (d.samples == VK_SAMPLE_COUNT_1_BIT)\n        out.push_back', '    if (false)\n        out.push_back')]),
    ('14 resolve: 06864 without the count', [
        ('"the image resolved into has " + std::to_string(uint32_t(d.resolveSamples)) + " samples; it must have 1',
         '"the image resolved into has several samples; it must have 1')]),
    ('14 resolve: no format rule', [
        ('    if (d.format != d.resolveFormat)\n', '    if (false)\n')]),
    ('14 resolve: an integer format resolved with AVERAGE allowed', [
        ('            if (d.mode != VK_RESOLVE_MODE_SAMPLE_ZERO_BIT)\n', '            if (false)\n')]),
    ('14 resolve: stencil checked against the depth modes', [
        ('(limits.stencilResolveModes & d.mode) == 0u', '(limits.depthResolveModes & d.mode) == 0u')]),
    ('14 resolve: the depth rule only for a depth-only format', [
        ('    if ((aspect & VK_IMAGE_ASPECT_DEPTH_BIT) != 0u && (limits.depthResolveModes & d.mode) == 0u)',
         '    if (aspect == VK_IMAGE_ASPECT_DEPTH_BIT && (limits.depthResolveModes & d.mode) == 0u)')]),
    ('14 resolve: 06865 before 06864', [
        ('    if (d.resolveSamples != VK_SAMPLE_COUNT_1_BIT)\n'
         '        out.push_back("the image resolved into has " + std::to_string(uint32_t(d.resolveSamples)) + " samples; it must have 1 (VUID-VkRenderingAttachmentInfo-imageView-06864)");\n'
         '    if (d.format != d.resolveFormat)\n'
         '        out.push_back("the attachment is " + std::string(NameOf(d.format)) + " and the image resolved into is " + std::string(NameOf(d.resolveFormat))\n'
         '                      + "; they must be the same (VUID-VkRenderingAttachmentInfo-imageView-06865)");\n',
         '    if (d.format != d.resolveFormat)\n'
         '        out.push_back("the attachment is " + std::string(NameOf(d.format)) + " and the image resolved into is " + std::string(NameOf(d.resolveFormat))\n'
         '                      + "; they must be the same (VUID-VkRenderingAttachmentInfo-imageView-06865)");\n'
         '    if (d.resolveSamples != VK_SAMPLE_COUNT_1_BIT)\n'
         '        out.push_back("the image resolved into has " + std::to_string(uint32_t(d.resolveSamples)) + " samples; it must have 1 (VUID-VkRenderingAttachmentInfo-imageView-06864)");\n')]),
    ('14 resolve: 06861 without its full VUID', [
        ('nothing to resolve (VUID-VkRenderingAttachmentInfo-imageView-06861)', 'nothing to resolve (06861)')]),
    ('14 resolve: MIN named MAX (passes)', [
        ('    case VK_RESOLVE_MODE_MIN_BIT: return "MIN";', '    case VK_RESOLVE_MODE_MIN_BIT: return "MAX";')]),
    # ---- Step 15: the attachments
    ('15 colour: the views swapped', [
        ('    a.imageView = multisampled;\n    a.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;\n    a.resolveMode = mode;\n    a.resolveImageView = resolved;',
         '    a.imageView = resolved;\n    a.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;\n    a.resolveMode = mode;\n    a.resolveImageView = multisampled;')]),
    ('15 depth: the colour layout', [
        ('    a.imageLayout = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL;\n    a.resolveMode = mode;',
         '    a.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;\n    a.resolveMode = mode;')]),
    ('15 colour: the mode given ignored', [
        ('    a.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;\n    a.resolveMode = mode;',
         '    a.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;\n    a.resolveMode = VK_RESOLVE_MODE_AVERAGE_BIT;')]),
    ('15 colour: LOAD, not CLEAR', [
        ('    a.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;\n    a.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;\n    a.clearValue.color = clear;',
         '    a.loadOp = VK_ATTACHMENT_LOAD_OP_LOAD;\n    a.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;\n    a.clearValue.color = clear;')]),
    ('15 colour: STORE', [
        ('    a.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;\n    a.clearValue.color = clear;',
         '    a.storeOp = VK_ATTACHMENT_STORE_OP_STORE;\n    a.clearValue.color = clear;')]),
    ('15 colour: sType not set', [
        ('    a.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;\n    a.imageView = multisampled;\n    a.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;',
         '    a.imageView = multisampled;\n    a.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;')]),
]
for name, pairs in M:
    for a, b in pairs: assert SRC.count(a) == 1, (name, a[:60], SRC.count(a))
W = Path(tempfile.mkdtemp())
shutil.copytree(C / 'frg', W / 'frg', ignore=shutil.ignore_patterns('build'))
for d in ('lessons', 'apps', 'progress'): (W / d).mkdir()
shutil.copytree(C / 'tools' / 'course', W / 'tools' / 'course')
for f in (W / 'frg' / 'src').rglob('*.cpp'): f.unlink()
for f in (H / 'include').rglob('*.hpp'): shutil.copy(f, W / 'frg' / 'include' / f.relative_to(H / 'include'))
env = {**os.environ, 'FRG_NO_RECORD': '1'}
def run(text):
    fastref.write_sources(text, W / 'frg' / 'src')        # only the pieces whose text changed are rewritten, and rebuilt
    r = subprocess.run('./TestEngine.sh 45', cwd=W / 'frg', shell=True, capture_output=True, text=True, env=env)
    lines = r.stdout.splitlines()
    passing = next((l.strip() for l in lines if re.match(r'^\s+\d+ of \d+ passing', l)), 'BUILD FAILED')
    return passing, [l.strip() for l in lines if l.startswith('  FAILED') or l.startswith('  CRASHED')]
p, f = run(SRC)
print(f'{"unchanged":72s} {p.split(".")[0]}  {f}', flush=True)
ONLY = os.environ.get('ONLY', '')
for name, pairs in M:
    if ONLY and name not in ONLY.split('|'): continue
    t = SRC
    for a, b in pairs: t = t.replace(a, b)
    p, f = run(t)
    print(f'{name:72s} {"CAUGHT" if f else "MISSED"} {p.split(".")[0]}  {f}', flush=True)
shutil.rmtree(W)
