# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 50's mutations: each one change to the reference framework's Lesson 50 code (refimpl.cpp), a mistake against
one of the page's rules, named with its step. Test50FormatSupport.cpp must catch every one, except those marked (passes): the
ones the page says no test can see ("checked only by reading it").
    python3 mutations.py COURSE > mutations.out
The tests, TestMain and TestCraft are compiled once; refimpl.cpp is compiled as lessonkit/fastref.py's pieces, so a
mutation recompiles only the piece it changed, then links. ONLY='name|name' runs only those (and "unchanged").
DRYRUN=1 checks every search string and stops before any compile. Each search string must occur exactly once."""
import os, shutil, subprocess, sys, tempfile
from pathlib import Path
sys.path.insert(0, 'MAINTAINERS/lessonkit')
import fastref  # noqa: E402

C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
REF = (H / 'refimpl.cpp').read_text()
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

F = C / 'frg'
W = Path(tempfile.mkdtemp())
shutil.copytree(F / 'include', W / 'include')
for f in (H / 'include').rglob('*.hpp'): shutil.copy(f, W / 'include' / f.relative_to(H / 'include'))
FLAGS = ['-std=c++20', '-O1', '-I', str(W / 'include'), '-I', str(F / 'third_party'), '-I', str(F / 'tests'), '-DFRG_HAS_SHADERC=1']
env = {**os.environ, 'FRG_NO_RECORD': '1'}
TESTS = []
for t in ('TestMain.cpp', 'TestCraft.cpp', 'Test50FormatSupport.cpp'):          # compiled once, before the loop
    o = W / (t[:-4] + '.o')
    subprocess.run(['g++', *FLAGS, '-c', str(F / 'tests' / t), '-o', str(o)], check=True)
    TESTS.append(str(o))


def run(src):
    try:
        objs = fastref.objects(src, FLAGS, cwd=str(F))
    except subprocess.CalledProcessError as e:
        return 'BUILD FAILED', [l for l in (e.stderr or '').splitlines() if 'error' in l][:2]
    b = subprocess.run(['g++', *TESTS, *objs, '-lshaderc', '-o', str(W / 't'), '-pthread', '-lvulkan'], capture_output=True, text=True)
    if b.returncode: return 'BUILD FAILED', [l for l in b.stderr.splitlines() if 'error' in l or 'undefined' in l][:2]
    r = subprocess.run([str(W / 't'), '-r=plain'], cwd=F, capture_output=True, text=True, env=env)
    lines = r.stdout.splitlines()
    passing = next((l.strip() for l in lines if 'passing' in l), None)
    failed = [l.strip() for l in lines if l.strip().startswith('FAILED')]
    if passing is None: return f'CRASHED (exit {r.returncode})', failed or [f'CRASHED (exit {r.returncode})']
    return passing, failed


p, f = run(REF)
print(f'{"unchanged":50s} {p.split(".")[0]}  {f}', flush=True)
ONLY = os.environ.get('ONLY', '')
for name, a, b in M:
    if ONLY and name not in ONLY.split('|'): continue
    p, f = run(REF.replace(a, b))
    verdict = 'BUILD FAILED' if p == 'BUILD FAILED' else 'CAUGHT' if f else 'MISSED'
    print(f'{name:50s} {verdict} {p.split(".")[0] if verdict != "BUILD FAILED" else ""}  {f}', flush=True)
shutil.rmtree(W)
shutil.rmtree(fastref.CACHE / 'obj' / fastref._sha(' '.join(FLAGS) + '|' + str(F)), ignore_errors=True)   # this run's objects
