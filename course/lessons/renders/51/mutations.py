# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 51's mutations: each one change to the reference engine's Lesson 51 code (refimpl.cpp), a mistake against one
of the page's rules, named with its step's subject. Test51Compressed.cpp must catch every one, except those marked
(passes): the ones the page says no test can see here ("checked only by reading it").
    python mutations.py <your course folder> > mutations.out      (Git Bash or cmd; TestEngine.bat finds cl)
Needs the reference engine (MAINTAINERS/engine_reference: not in your copy); mutations.out is its run.
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (validation layer 1.4.357)
and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, as TestEngine.bat builds: cl, /W3.
Each mutation edits refimpl.cpp, puts it in a copy of the course's frg/ as its only source (src/Reference.cpp), and
runs TestEngine.bat 51 there, as the learner runs it from a Windows prompt (Git's Unix tools off PATH). The reference's
headers are copied over the course's once, before the first run. TestEngine.bat builds every file again on each run. A
run still going after LIMIT seconds is ended with taskkill /T /F, and what it printed up to then is reported.
ONLY='name|name' runs only those (a name that matches none runs only "unchanged"). PART=k/n runs every n-th mutation
from the k-th (part 1 also runs "unchanged"). DRYRUN=1 checks every search string and stops before any compile.
Each search string must occur exactly once in refimpl.cpp.
Verdicts: CAUGHT (a test fails or crashes, or the whole run crashes), MISSED (every test passes), WAITS (a function is
still to write), NOT BUILT (the mutation itself is wrong), NO COUNT (no summary line: nothing to count).
The three marked "(passes)" cannot be caught on this GPU: lavapipe has every BC format with all three features and no
ETC2/EAC or ASTC LDR format with any, so "all of the family" and "any of it", and "all three features" and "any one",
give the same answers; and its compressed formats have the same features with linear tiling as with optimal.
Moved to Windows on 8 December 2026, the list of mutations unchanged."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path

C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
REF = (H / 'refimpl.cpp').read_text(encoding='utf-8')
LIMIT = 900   # seconds: a run builds every file again first
M = [
    ('blocks: rounded down', 'return (texels + block - 1u) / block; };   // rounded up', 'return texels / block; };'),
    ('blocks: height by width', 'blocks(extent.height, format.blockExtent.height)', 'blocks(extent.height, format.blockExtent.width)'),
    ('blocks: depth as 1', 'blocks(extent.depth, format.blockExtent.depth)};', '1u};'),
    ('bytes: blockBytes lost', 'return VkDeviceSize{b.width} * b.height * b.depth * format.blockBytes;', 'return VkDeviceSize{b.width} * b.height * b.depth;'),
    ('bytes: 32-bit product', 'return VkDeviceSize{b.width} * b.height * b.depth * format.blockBytes;', 'return VkDeviceSize(b.width * b.height * b.depth * format.blockBytes);'),
    ('image: unknown format allowed', 'if (f == nullptr)\n        return Error(ErrorCode::InvalidArgument, "the format table has no "', 'if (false)\n        return Error(ErrorCode::InvalidArgument, "the format table has no "'),
    ('image: depth-stencil allowed', 'if (depth && stencil)\n        return Error(ErrorCode::InvalidArgument', 'if (false)\n        return Error(ErrorCode::InvalidArgument'),
    ('image: depth or stencil refused', 'if (depth && stencil)\n        return Error(ErrorCode::InvalidArgument', 'if (depth || stencil)\n        return Error(ErrorCode::InvalidArgument'),
    ('image: layers lost', 'total += LevelBytes(*f, MipExtent(ExtentOf(desc), level)) * desc.arrayLayers;', 'total += LevelBytes(*f, MipExtent(ExtentOf(desc), level));'),
    ('image: level 0 only', 'total += LevelBytes(*f, MipExtent(ExtentOf(desc), level)) * desc.arrayLayers;', 'total += LevelBytes(*f, ExtentOf(desc)) * desc.arrayLayers;'),
    ('image: last level lost', 'for (uint32_t level = 0; level < desc.mipLevels; ++level)\n        total +=', 'for (uint32_t level = 0; level + 1u < desc.mipLevels; ++level)\n        total +='),
    ('image: depth-stencil as NotSupported', 'return Error(ErrorCode::InvalidArgument, std::string(f->name) + " holds depth and stencil', 'return Error(ErrorCode::NotSupported, std::string(f->name) + " holds depth and stencil'),
    ('copy: offset x not checked', 'offset("x", region.imageOffset.x, block.width, "07274");', ''),
    ('copy: height by width', 'extent("height", region.imageOffset.y, region.imageExtent.height, block.height, level.height, "00208");', 'extent("height", region.imageOffset.y, region.imageExtent.height, block.width, level.height, "00208");'),
    ('copy: image height by width', 'if (region.bufferImageHeight % block.height != 0u)', 'if (region.bufferImageHeight % block.width != 0u)'),
    ('copy: unknown format not checked', 'if (f == nullptr)\n        return problems;', 'if (false)\n        return problems;'),
    ('copy: offset y by width', 'offset("y", region.imageOffset.y, block.height, "07275");', 'offset("y", region.imageOffset.y, block.width, "07275");'),
    ('copy: level 0 edge', 'const VkExtent3D level = MipExtent(ExtentOf(image), region.imageSubresource.mipLevel);', 'const VkExtent3D level = ExtentOf(image);'),
    ('copy: edge ignored', 'if (static_cast<uint32_t>(start) + value != edge && value % size != 0u)', 'if (value % size != 0u)'),
    ('copy: edge from 0', 'if (static_cast<uint32_t>(start) + value != edge && value % size != 0u)', 'if (value != edge && value % size != 0u)'),
    ('copy: extent not checked', 'if (static_cast<uint32_t>(start) + value != edge && value % size != 0u)', 'if (false)'),
    ('copy: row length not checked', 'if (region.bufferRowLength % block.width != 0u)', 'if (false)'),
    ('copy: image height not checked', 'if (region.bufferImageHeight % block.height != 0u)', 'if (false)'),
    ('copy: offset not checked', 'if (!depthOrStencil && region.bufferOffset % f->blockBytes != 0u)', 'if (false)'),
    ('copy: offset by 4', 'if (!depthOrStencil && region.bufferOffset % f->blockBytes != 0u)', 'if (!depthOrStencil && region.bufferOffset % 4u != 0u)'),
    ('copy: depth not exempt', 'if (!depthOrStencil && region.bufferOffset % f->blockBytes != 0u)', 'if (region.bufferOffset % f->blockBytes != 0u)'),
    ('copy: wrong VUID', '" bytes (VUID-vkCmdCopyBufferToImage-dstImage-07975)"', '" bytes (VUID-vkCmdCopyBufferToImage-dstImage-07974)"'),
    ('copy: extents put first', 'problems.push_back(std::string("imageExtent.") + axis', 'problems.insert(problems.begin(), std::string("imageExtent.") + axis'),
    ('copy: returns after the offsets', '    extent("width", region.imageOffset.x,', '    if (!problems.empty()) return problems; extent("width", region.imageOffset.x,'),
    ('copy: uncompressed formats skipped', 'if (f == nullptr)\n        return problems;', 'if (f == nullptr || !f->compressed)\n        return problems;'),
    ('family: BC7 lost', 'case CompressionFamily::Bc: return name.starts_with("VK_FORMAT_BC");', 'case CompressionFamily::Bc: return name.starts_with("VK_FORMAT_BC") && !name.starts_with("VK_FORMAT_BC7");'),
    ('family: EAC lost', '|| name.starts_with("VK_FORMAT_EAC_");', ';'),
    ('family: ASTC HDR in', 'return name.starts_with("VK_FORMAT_ASTC_") && (name.ends_with("_UNORM_BLOCK") || name.ends_with("_SRGB_BLOCK"));', 'return name.starts_with("VK_FORMAT_ASTC_");'),
    ('family: ASTC SRGB lost', 'return name.starts_with("VK_FORMAT_ASTC_") && (name.ends_with("_UNORM_BLOCK") || name.ends_with("_SRGB_BLOCK"));', 'return name.starts_with("VK_FORMAT_ASTC_") && name.ends_with("_UNORM_BLOCK");'),
    ('family: not in the table\'s order', 'if (f.compressed && InCompressionFamily51(f.name, family))\n            formats.push_back(f.format);', 'if (f.compressed && InCompressionFamily51(f.name, family))\n            formats.insert(formats.begin(), f.format);'),
    ('has: any format enough (passes)', 'if ((QueryFormatFeatures(physical, format).optimal & need) != need)\n            return false;                        // the rule is all of the family, or the family is not there\n    return true;', 'if ((QueryFormatFeatures(physical, format).optimal & need) == need)\n            return true;\n    return false;'),
    ('has: linear tiling (passes)', 'if ((QueryFormatFeatures(physical, format).optimal & need) != need)', 'if ((QueryFormatFeatures(physical, format).linear & need) != need)'),
    ('has: empty family true', 'for (VkFormat format : FamilyFormats(family))\n        if', 'for (VkFormat format : FamilyFormats(CompressionFamily::Bc))\n        if'),
    ('has: any one feature enough (passes)', 'if ((QueryFormatFeatures(physical, format).optimal & need) != need)', 'if ((QueryFormatFeatures(physical, format).optimal & need) == 0u)'),
    ('pack: codes not masked', 'bits |= static_cast<uint32_t>(codes[i] & 3u) << (2u * i);', 'bits |= static_cast<uint32_t>(codes[i]) << (2u * i);'),
    ('pack: codes reversed', 'bits |= static_cast<uint32_t>(codes[i] & 3u) << (2u * i);', 'bits |= static_cast<uint32_t>(codes[15u - i] & 3u) << (2u * i);'),
    ('pack: colours big-endian', 'return {std::byte(color0 & 0xFFu), std::byte(color0 >> 8),', 'return {std::byte(color0 >> 8), std::byte(color0 & 0xFFu),'),
    ('pack: colours swapped', 'std::byte(color1 & 0xFFu), std::byte(color1 >> 8),\n            std::byte(bits', 'std::byte(color0 & 0xFFu), std::byte(color0 >> 8),\n            std::byte(bits'),
    ('decode: colours swapped', 'const uint32_t c0 = byte(0) | byte(1) << 8, c1 = byte(2) | byte(3) << 8;', 'const uint32_t c1 = byte(0) | byte(1) << 8, c0 = byte(2) | byte(3) << 8;'),
    ('decode: bits big-endian', 'const uint32_t bits = byte(4) | byte(5) << 8 | byte(6) << 16 | byte(7) << 24;', 'const uint32_t bits = byte(7) | byte(6) << 8 | byte(5) << 16 | byte(4) << 24;'),
    ('decode: red and blue swapped', 'return std::array<double, 3>{static_cast<double>(c >> 11) / 31.0, static_cast<double>((c >> 5) & 63u) / 63.0,\n                                     static_cast<double>(c & 31u) / 31.0};', 'return std::array<double, 3>{static_cast<double>(c & 31u) / 31.0, static_cast<double>((c >> 5) & 63u) / 63.0,\n                                     static_cast<double>(c >> 11) / 31.0};'),
    ('decode: green over 31', 'static_cast<double>((c >> 5) & 63u) / 63.0,', 'static_cast<double>((c >> 5) & 31u) / 31.0,'),
    ('decode: mode by >=', ': c0 > c1   ? (code == 2u', ': c0 >= c1  ? (code == 2u'),
    ('decode: thirds swapped', '(code == 2u ? (2.0 * a + b) / 3.0 : (a + 2.0 * b) / 3.0)', '(code == 2u ? (a + 2.0 * b) / 3.0 : (2.0 * a + b) / 3.0)'),
    ('decode: black is white', ': (code == 2u ? (a + b) / 2.0 : 0.0);', ': (code == 2u ? (a + b) / 2.0 : 1.0);'),
    ('decode: alpha always', 't.rgba[3] = (alpha && c0 <= c1 && code == 3u) ? 0.0 : 1.0;', 't.rgba[3] = (c0 <= c1 && code == 3u) ? 0.0 : 1.0;'),
    ('decode: alpha in four-colour mode', 't.rgba[3] = (alpha && c0 <= c1 && code == 3u) ? 0.0 : 1.0;', 't.rgba[3] = (alpha && code == 3u) ? 0.0 : 1.0;'),
    ('decode: alpha never', 't.rgba[3] = (alpha && c0 <= c1 && code == 3u) ? 0.0 : 1.0;', 't.rgba[3] = 1.0;'),
    ('decode: texels in reverse order', 'const uint32_t code = (bits >> (2u * i)) & 3u;', 'const uint32_t code = (bits >> (2u * (15u - i))) & 3u;'),
    ('decode: rounded to 8 bits', ': (code == 2u ? (a + b) / 2.0 : 0.0);   // 3 with color0 <= color1: black', ': (code == 2u ? (a + b) / 2.0 : 0.0); t.rgba[k] = std::round(t.rgba[k] * 255.0) / 255.0;   // 3 with color0 <= color1: black'),
]
for name, a, b in M: assert REF.count(a) == 1, (name, REF.count(a))
if os.environ.get('DRYRUN'):
    print(f'{len(M)} mutations of refimpl.cpp: every search string found exactly once'); sys.exit(0)

W = Path(tempfile.mkdtemp(prefix='mut51-'))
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
    p = subprocess.Popen(['cmd', '/c', str(W / 'frg' / 'TestEngine.bat'), '51'], cwd=W / 'frg', stdout=subprocess.PIPE,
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
