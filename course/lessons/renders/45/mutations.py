# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 45's mutations: each one a change to the reference engine's Lesson 45 code (refimpl.cpp), a mistake a learner
could make or a rule on the page names. Test45Multisample.cpp must catch every one, except those marked (passes),
which the page names as "checked only by reading it", each with its reason.
    python mutations.py <your course folder> > mutations.out      (Git Bash or cmd; TestEngine.bat finds cl)
Needs the reference engine (MAINTAINERS/engine_reference: not in your copy).
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 and Mesa's lavapipe,
`llvmpipe (LLVM 21.1.7, 256 bits)`, as TestEngine.bat builds: cl, /W3.
Each mutation edits refimpl.cpp, puts it in a copy of the course's frg/ as its only source (src/Reference.cpp), and
runs TestEngine.bat 45 there, as the learner runs it from a Windows prompt (Git's Unix tools off PATH). TestEngine.bat
builds every file again on each run. A run still going after LIMIT seconds is ended with taskkill /T /F, and what it
printed up to then is reported. ONLY='name|name' runs only those (a name that matches none runs only "unchanged").
PART=k/n runs every n-th mutation from the k-th (part 1 also runs "unchanged"). DRYRUN=1 checks every search string
and stops before any compile. Each search string must occur exactly once in refimpl.cpp.
Verdicts: CAUGHT (a test fails or crashes, or the whole run crashes), MISSED (every test passes), WAITS (a function is
still to write), NOT BUILT (the mutation itself is wrong), NO COUNT (no summary line: nothing to count). Under a
mutation whose test crashed, indented, the lines that say how.
The mutations are grouped by the build step whose rules they break (FRG edition, 13 November 2026), each name starting
with the step's number. A name ending "(passes)" breaks a rule no test of this lesson can see on the course's GPU: the
page says "checked only by reading it", and the run shows that the tests pass.
The reference's GraphicsPipelineBuilder::Build has MissingDeviceFeatures' rules written out (an earlier lesson's
function may not call a later one's), so "10 build: ..." mutates that copy; the learner's Build calls the function.
Moved to Windows on 6 December 2026, the list of mutations unchanged; three added on 7 December (a SetAlphaToOne that
turns on sampleRateShading too, and two HighestSampleCount walks), run with ONLY and merged in list order."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path

C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
SRC = (H / 'refimpl.cpp').read_text(encoding='utf-8')
LIMIT = 900   # seconds: a run builds every file again first
# (name, [(search, replacement), ...])
M = [
    # ---- Step 9: two rows and two setters
    ('9 setter: SetAlphaToOne stores nothing', [
        ('DeviceBuilder& DeviceBuilder::SetAlphaToOne(bool e) { desc_.features.alphaToOne = e; return *this; }',
         'DeviceBuilder& DeviceBuilder::SetAlphaToOne(bool e) { (void)e; return *this; }')]),
    ('9 setter: SetAlphaToOne turns on sampleRateShading too', [
        ('DeviceBuilder& DeviceBuilder::SetAlphaToOne(bool e) { desc_.features.alphaToOne = e; return *this; }',
         'DeviceBuilder& DeviceBuilder::SetAlphaToOne(bool e) { desc_.features.alphaToOne = e; desc_.features.sampleRateShading = e; return *this; }')]),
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
    ('12 highest: atMost itself not allowed', [
        ('if (bit <= uint32_t(atMost) && (allowed & bit) != 0u)', 'if (bit < uint32_t(atMost) && (allowed & bit) != 0u)')]),
    ('12 highest: the walk starts at 32', [
        ('for (uint32_t bit = VK_SAMPLE_COUNT_64_BIT; bit > VK_SAMPLE_COUNT_1_BIT; bit >>= 1u)\n        if (bit <= uint32_t(atMost)',
         'for (uint32_t bit = VK_SAMPLE_COUNT_32_BIT; bit > VK_SAMPLE_COUNT_1_BIT; bit >>= 1u)\n        if (bit <= uint32_t(atMost)')]),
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
    for a, b in pairs: assert SRC.count(a) == 1, (name, SRC.count(a), a[:60])
if os.environ.get('DRYRUN'):
    print(f'{len(M)} mutations of refimpl.cpp: every search string found exactly once'); sys.exit(0)
W = Path(tempfile.mkdtemp(prefix='mut45-'))
shutil.copytree(C / 'frg', W / 'frg', ignore=shutil.ignore_patterns('build'))
for d in ('lessons', 'apps', 'progress'): (W / d).mkdir()
shutil.copytree(C / 'tools' / 'course', W / 'tools' / 'course')
for f in (C / 'lessons').glob('*.html'): (W / 'lessons' / f.name).touch()
for f in (W / 'frg' / 'src').rglob('*.cpp'): f.unlink()
for f in (H / 'include').rglob('*.hpp'):                       # the reference's headers, its templates written in
    (W / 'frg' / 'include' / f.relative_to(H / 'include')).parent.mkdir(parents=True, exist_ok=True)
    shutil.copy(f, W / 'frg' / 'include' / f.relative_to(H / 'include'))
# As from a Windows prompt: Git's Unix folders off PATH, or `find` and `sort` in the .bat resolve to the Unix tools.
PATH = [p for p in os.environ['PATH'].split(os.pathsep)
        if not any(s in p.lower().replace('\\', '/') + '/' for s in ('/git/usr/', '/git/mingw64/', '/git/bin/'))]
env = {**os.environ, 'PATH': os.pathsep.join(PATH), 'FRG_NO_RECORD': '1'}
CRASH = re.compile(r'(?i)crash|exception|violation|divide|0xc0|sigsegv')


def run(ref):
    (W / 'frg' / 'src' / 'Reference.cpp').write_text(ref, encoding='utf-8')
    p = subprocess.Popen(['cmd', '/c', str(W / 'frg' / 'TestEngine.bat'), '45'], cwd=W / 'frg', stdout=subprocess.PIPE,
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
    print(f'{"unchanged":72s} {p}  {f}', flush=True)
for name, pairs in JOBS:
    text = SRC
    for a, b in pairs: text = text.replace(a, b)
    v, p, f, lines = run(text)
    print(f'{name:72s} {v} {p}  {f}', flush=True)
    show = '.' if os.environ.get('SHOWALL') or v == 'NO COUNT' else \
           CRASH if p.startswith('the run crashed') or any(x.startswith('CRASHED') for x in f) else None
    if show:
        for l in lines:
            if re.search(show, l) and not l.startswith('  FAILED') and not l.startswith('  CRASHED'):
                print(f'    | {l.strip()}', flush=True)
shutil.rmtree(W, ignore_errors=True)
