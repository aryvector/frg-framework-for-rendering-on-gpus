# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 50's mutations: each one change to the reference engine's Lesson 50 code (refimpl.cpp), a mistake against one
of the page's rules, named with its step. Test50FormatSupport.cpp must catch every one, except those marked (passes):
the ones the page says no test can see ("checked only by reading it").
    python mutations.py <your course folder> > mutations.out      (Git Bash or cmd; TestEngine.bat finds cl)
Needs the reference engine (MAINTAINERS/engine_reference: not in your copy); mutations.out is its run.
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (validation layer 1.4.357)
and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, as TestEngine.bat builds: cl, /W3.
Each mutation edits refimpl.cpp, puts it in a copy of the course's frg/ as its only source (src/Reference.cpp), and
runs TestEngine.bat 50 there, as the learner runs it from a Windows prompt (Git's Unix tools off PATH). The reference's
headers are copied over the course's once, before the first run. TestEngine.bat builds every file again on each run. A
run still going after LIMIT seconds is ended with taskkill /T /F, and what it printed up to then is reported.
ONLY='name|name' runs only those (a name that matches none runs only "unchanged"). PART=k/n runs every n-th mutation
from the k-th (part 1 also runs "unchanged"). DRYRUN=1 checks every search string and stops before any compile.
Each search string must occur exactly once in refimpl.cpp.
Verdicts: CAUGHT (a test fails or crashes, or the whole run crashes), MISSED (every test passes), WAITS (a function is
still to write), NOT BUILT (the mutation itself is wrong), NO COUNT (no summary line: nothing to count).
Moved to Windows on 6 December 2026, the list of mutations unchanged."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path

C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
REF = (H / 'refimpl.cpp').read_text(encoding='utf-8')
LIMIT = 900   # seconds: a run builds every file again first
M = [
    # Step 8
    ('8 features: 1.0 struct read', 'f.optimal = three.optimalTilingFeatures;', 'f.optimal = two.formatProperties.optimalTilingFeatures;'),
    ('8 features: no chain', 'two.pNext = &three;', 'two.pNext = nullptr;'),
    ('8 features: linear and optimal swapped', 'f.linear = three.linearTilingFeatures;\n    f.optimal = three.optimalTilingFeatures;', 'f.linear = three.optimalTilingFeatures;\n    f.optimal = three.linearTilingFeatures;'),
    ('8 features: buffer lost', 'f.buffer = three.bufferFeatures;', 'f.buffer = 0u;'),
    ('8 tiling: linear for optimal', 'case VK_IMAGE_TILING_OPTIMAL: return features.optimal;', 'case VK_IMAGE_TILING_OPTIMAL: return features.linear;'),
    ('8 tiling: others optimal', 'default: return 0u;                          // DRM format modifiers have features of their own', 'default: return features.optimal;'),
    ('8 names: no separator', 'out += (out.empty() ? "" : " | ") + std::string(name);\n            features &= ~bit;', 'out += std::string(name);\n            features &= ~bit;'),
    ('8 names: bit not cleared', 'out += (out.empty() ? "" : " | ") + std::string(name);\n            features &= ~bit;', 'out += (out.empty() ? "" : " | ") + std::string(name);'),
    ('8 names: empty not none', 'return out.empty() ? "none" : out;\n}\n\nVkFormatFeatureFlags2 FeaturesForImageUsage', 'return out;\n}\n\nVkFormatFeatureFlags2 FeaturesForImageUsage'),
    ('8 names: unnamed bits dropped', 'if (features != 0u)                          // an extension', 'if (false)                          // an extension'),
    # Step 9
    ('9 usage: sampled needs nothing', 'if ((usage & VK_IMAGE_USAGE_SAMPLED_BIT) != 0u) need |= VK_FORMAT_FEATURE_2_SAMPLED_IMAGE_BIT;', ''),
    ('9 usage: storage as sampled', 'if ((usage & VK_IMAGE_USAGE_STORAGE_BIT) != 0u) need |= VK_FORMAT_FEATURE_2_STORAGE_IMAGE_BIT;', 'if ((usage & VK_IMAGE_USAGE_STORAGE_BIT) != 0u) need |= VK_FORMAT_FEATURE_2_SAMPLED_IMAGE_BIT;'),
    ('9 usage: transfer dst lost', 'if ((usage & VK_IMAGE_USAGE_TRANSFER_DST_BIT) != 0u) need |= VK_FORMAT_FEATURE_2_TRANSFER_DST_BIT;', ''),
    ('9 usage: input as colour', 'need |= VK_FORMAT_FEATURE_2_DEPTH_STENCIL_ATTACHMENT_BIT;\n    return need;', 'need |= VK_FORMAT_FEATURE_2_DEPTH_STENCIL_ATTACHMENT_BIT;\n    if ((usage & VK_IMAGE_USAGE_INPUT_ATTACHMENT_BIT) != 0u) need |= VK_FORMAT_FEATURE_2_COLOR_ATTACHMENT_BIT;\n    return need;'),
    ('9 problems: always optimal', 'const VkFormatFeatureFlags2 have = TilingFeatures(features, desc.tiling);', 'const VkFormatFeatureFlags2 have = features.optimal;'),
    ('9 problems: no-features check gone', '    if (have == 0u)\n    {', '    if (false)\n    {'),
    ('9 problems: first only', 'problems.push_back(std::string(n.usageName) + " usage needs the format feature " + FormatFeatureNames(n.feature) + ", which " +', 'if (problems.empty()) problems.push_back(std::string(n.usageName) + " usage needs the format feature " + FormatFeatureNames(n.feature) + ", which " +'),
    ('9 problems: storage VUID wrong', '"VUID-VkImageViewCreateInfo-usage-02275"', '"VUID-VkImageViewCreateInfo-usage-02274"'),
    ('9 problems: input either ignored', 'if ((desc.usage & VK_IMAGE_USAGE_INPUT_ATTACHMENT_BIT) != 0u && (have & attachment) == 0u)', 'if ((desc.usage & VK_IMAGE_USAGE_INPUT_ATTACHMENT_BIT) != 0u && (have & VK_FORMAT_FEATURE_2_COLOR_ATTACHMENT_BIT) == 0u)'),
    ('9 problems: input not checked', 'if ((desc.usage & VK_IMAGE_USAGE_INPUT_ATTACHMENT_BIT) != 0u && (have & attachment) == 0u)', 'if (false)'),
    # Step 10
    ('10 limits: flags not passed', '    info.flags = desc.flags;\n    VkImageFormatProperties2', '    VkImageFormatProperties2'),
    ('10 limits: tiling not passed', '    info.tiling = desc.tiling;\n    info.usage', '    info.tiling = VK_IMAGE_TILING_OPTIMAL;\n    info.usage'),
    ('10 limits: refusal as failure', 'if (r == VK_ERROR_FORMAT_NOT_SUPPORTED)\n    {\n        char flags[16];', 'if (false)\n    {\n        char flags[16];'),
    ('10 limits: mips lost', 'limits.maxMipLevels = p.maxMipLevels;', 'limits.maxMipLevels = 1u;'),
    ('10 limits: layers lost', 'limits.maxArrayLayers = p.maxArrayLayers;', 'limits.maxArrayLayers = 1u;'),
    ('10 limits: size lost', 'limits.maxResourceSize = p.maxResourceSize;', 'limits.maxResourceSize = 0u;'),
    ('10 limit: equal refused', 'if (value > most)', 'if (value >= most)'),
    ('10 limit: height as width', 'over("the height", desc.extent.height, limits.maxExtent.height, "extent-02253");', 'over("the height", desc.extent.height, limits.maxExtent.width, "extent-02253");'),
    ('10 limit: depth not checked', 'over("the depth", desc.depth, limits.maxExtent.depth, "extent-02254");', ''),
    ('10 limit: layers not checked', 'over("arrayLayers", desc.arrayLayers, limits.maxArrayLayers, "arrayLayers-02256");', ''),
    ('10 limit: samples not checked', 'if ((limits.sampleCounts & desc.samples) == 0u)', 'if (false)'),
    ('10 limits: flags in decimal', 'std::snprintf(flags, sizeof flags, "0x%x", desc.flags);', 'std::snprintf(flags, sizeof flags, "%u", desc.flags);'),
    ('10 limits: another failure as NotSupported (passes)', 'return Error(ErrorCode::VulkanCallFailed, "vkGetPhysicalDeviceImageFormatProperties2", r);',
     'return Error(ErrorCode::NotSupported, std::string("vkGetPhysicalDeviceImageFormatProperties2 failed"));'),
    ('10 limits: refusal logged (passes)', 'return Error(ErrorCode::NotSupported, "the device makes no "',
     'LogError() << std::string_view("refused") << End();\n        return Error(ErrorCode::NotSupported, "the device makes no "'),
    ('10 limit: maxResourceSize checked', '    if ((limits.sampleCounts & desc.samples) == 0u)',
     '    if (VkDeviceSize(desc.extent.width) * desc.extent.height * 4u > limits.maxResourceSize) problems.push_back("too many bytes");\n    if ((limits.sampleCounts & desc.samples) == 0u)'),
    # Step 11
    ('11 check: limits always asked', '    if (problems.empty())                        // the features allow it: now the limits of this kind of image', '    if (true)'),
    ('11 check: refusal not a reason', 'problems.push_back(limits.GetError().Detail() + " (VUID-VkImageCreateInfo-imageCreateMaxMipLevels-02251)");', ';'),
    ('11 check: limit problems ignored', 'problems = ImageLimitProblems(desc, *limits);', ';'),
    ('11 check: no debug name', '(desc.debugName.empty() ? std::string() : " \'" + desc.debugName + "\'")', 'std::string()'),
    ('11 check: no count', 'std::to_string(problems.size()) + (problems.size() == 1u ? " reason:" : " reasons:");', 'std::string(" reasons:");'),
    ('11 check: a failed query taken as a reason (passes)', 'if (!limits && limits.GetError().Code() != ErrorCode::NotSupported)\n            return limits.GetError();',
     'if (false)\n            return limits.GetError();'),
    ('11 check: no reasons still an error', '    if (problems.empty())\n        return {};\n    std::string all', '    std::string all'),
    ('11 check: refusal logged', '    return Error(ErrorCode::NotSupported, all);', '    LogError() << std::string_view(all) << End();\n    return Error(ErrorCode::NotSupported, all);'),
]
for name, a, b in M: assert REF.count(a) == 1, (name, REF.count(a))
if os.environ.get('DRYRUN'):
    print(f'{len(M)} mutations of refimpl.cpp: every search string found exactly once'); sys.exit(0)

W = Path(tempfile.mkdtemp(prefix='mut50-'))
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
CRASH = re.compile(r'(?i)crash|exception|violation|divide|0xc0')


def run(ref):
    (W / 'frg' / 'src' / 'Reference.cpp').write_text(ref, encoding='utf-8')
    p = subprocess.Popen(['cmd', '/c', str(W / 'frg' / 'TestEngine.bat'), '50'], cwd=W / 'frg', stdout=subprocess.PIPE,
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
JOBS = [(name, a, b) for i, (name, a, b) in enumerate(M) if i % n == k - 1 and (not ONLY or name in ONLY.split('|'))]
if k == 1:
    v, p, f, _ = run(REF)
    print(f'{"unchanged":52s} {p}  {f}', flush=True)
for name, a, b in JOBS:
    v, p, f, lines = run(REF.replace(a, b))
    print(f'{name:52s} {v} {p}  {f}', flush=True)
    if p.startswith('the run crashed') or any(x.startswith('CRASHED') for x in f):
        for l in lines:
            if CRASH.search(l) and not l.startswith('  FAILED') and not l.startswith('  CRASHED'):
                print(f'    | {l.strip()}', flush=True)
shutil.rmtree(W, ignore_errors=True)
