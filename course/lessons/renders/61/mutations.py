# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 61's mutations: each one change to the reference engine's Lesson 61 code (refimpl.cpp), a mistake against one
of the page's rules, named with what it breaks (rendering, info: Step 7; begin: Step 8; check: Step 9; queries:
Step 10; execute: Step 11). Test61Secondary.cpp must catch every one, except those marked (passes): the ones the page
says no test can see ("checked only by reading").
    python mutations.py <your course folder> > mutations.out      (Git Bash or cmd; TestEngine.bat finds cl)
Needs the reference engine (MAINTAINERS/engine_reference: not in your copy); mutations.out is its run.
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (validation layer 1.4.357)
and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, as TestEngine.bat builds: cl, /W3.
Each mutation edits refimpl.cpp, puts it in a copy of the course's frg/ as its only source (src/Reference.cpp), and
runs TestEngine.bat 61 there, as the learner runs it from a Windows prompt (Git's Unix tools off PATH). The reference's
headers are copied over the course's once, before the first run. TestEngine.bat builds every file again on each run. A
run still going after LIMIT seconds is ended with taskkill /T /F, and what it printed up to then is reported.
ONLY='name|name' runs only those (a name that matches none runs only "unchanged"). PART=k/n runs every n-th of the
chosen mutations from the k-th (part 1 also runs "unchanged"). DRYRUN=1 checks every search string and stops there.
KEEP=DIR writes what each run printed to DIR/NN.txt: 00 the unchanged run, then each mutation by its place in the list
(01 to 36), to read what the tests (and the layer, through them) said. With ONLY, NN is the place among those chosen.
UNGUARDED=1 runs the tests with their two guards (ContinueProblem and InheritanceProblem, in Test61Secondary.cpp) made
to find nothing, in the copy only, to see what the mistakes they catch first do without them. unguarded.out, from cmd:
    set UNGUARDED=1
    set KEEP=unguarded-runs
    set "ONLY=rendering: formats pointer lost|rendering: samples lost|begin: no RENDER_PASS_CONTINUE|begin: rendering not passed|info: a render pass named"
    python mutations.py <your course folder> > unguarded.out
Each search string must occur exactly once in refimpl.cpp.
Verdicts: CAUGHT (a test fails or crashes, or the whole run crashes), MISSED (every test passes), WAITS (a function is
still to write), NOT BUILT (the mutation itself is wrong), NO COUNT (no summary line: nothing to count)."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path

C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
REF = (H / 'refimpl.cpp').read_text(encoding='utf-8')
LIMIT = 900   # seconds: a run builds every file again first
M = [
    ('rendering: formats pointer lost', 'i.colorAttachmentCount = uint32_t(r.colorFormats.size()); i.pColorAttachmentFormats = r.colorFormats.data();', 'i.colorAttachmentCount = uint32_t(r.colorFormats.size());'),
    ('rendering: stencil from depth', 'i.stencilAttachmentFormat = r.stencilFormat;', 'i.stencilAttachmentFormat = r.depthFormat;'),
    ('rendering: samples lost', 'i.rasterizationSamples = r.samples; i.viewMask = r.viewMask; return i;', 'i.viewMask = r.viewMask; return i;'),
    ('info: rendering not chained', 'i.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_INHERITANCE_INFO; i.pNext = rendering;', 'i.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_INHERITANCE_INFO;'),
    ('info: occlusion ignored', 'i.occlusionQueryEnable = q.occlusion ? VK_TRUE : VK_FALSE;', 'i.occlusionQueryEnable = VK_FALSE;'),
    ('info: statistics lost', 'i.queryFlags = q.occlusionFlags; i.pipelineStatistics = q.statistics;', 'i.queryFlags = q.occlusionFlags;'),
    ('begin: no RENDER_PASS_CONTINUE', '    if (rendering) usage |= VK_COMMAND_BUFFER_USAGE_RENDER_PASS_CONTINUE_BIT;\n', ''),
    ('begin: RENDER_PASS_CONTINUE always', '    if (rendering) usage |= VK_COMMAND_BUFFER_USAGE_RENDER_PASS_CONTINUE_BIT;\n', '    usage |= VK_COMMAND_BUFFER_USAGE_RENDER_PASS_CONTINUE_BIT;\n'),
    ('begin: rendering not passed', 'const VkCommandBufferInheritanceInfo info = MakeInheritanceInfo(queries, rendering ? &r : nullptr);', 'const VkCommandBufferInheritanceInfo info = MakeInheritanceInfo(queries, nullptr);'),
    ('check: flags not checked', '    if (!(flags & VK_RENDERING_CONTENTS_SECONDARY_COMMAND_BUFFERS_BIT))\n', '    if (false)\n'),
    ('check: count not checked', '    if (p.colorFormats.size() != s.colorFormats.size())\n        m.push_back', '    if (false)\n        m.push_back'),
    ('check: UNDEFINED compared', 'if (p.colorFormats[i] != VK_FORMAT_UNDEFINED && p.colorFormats[i] != s.colorFormats[i])', 'if (p.colorFormats[i] != s.colorFormats[i])'),
    ('check: format index lost', '"colour attachment " + std::to_string(i) + ": the secondary', '"colour attachment: the secondary'),
    ('check: depth compared without one', 'if (p.depthFormat != VK_FORMAT_UNDEFINED && p.depthFormat != s.depthFormat)', 'if (p.depthFormat != s.depthFormat)'),
    ('check: stencil not checked', 'if (p.stencilFormat != VK_FORMAT_UNDEFINED && p.stencilFormat != s.stencilFormat)', 'if (false)'),
    ('check: samples with no attachment', '    if (!rules.empty() && p.samples != s.samples)', '    if (p.samples != s.samples)'),
    ('check: other flags not checked', '    if (other != 0u)                                         // every secondary here is told flags 0', '    if (false)'),
    ('check: samples always the colour rule', '    if (anyColour) rules = "VUID-vkCmdExecuteCommands-pNext-06035";',
     '    rules = "VUID-vkCmdExecuteCommands-pNext-06035";'),
    ('check: view mask not checked', '    if (p.viewMask != s.viewMask)\n        m.push_back("the secondary was told view mask', '    if (false)\n        m.push_back("the secondary was told view mask'),
    ('queries: statistics alone ignored', '    if (!a.occlusion && a.statistics == 0u) return m;', '    if (!a.occlusion) return m;'),
    ('queries: feature not checked', '    if (!feature) {\n        m.push_back', '    if (false) {\n        m.push_back'),
    ('queries: no stop without feature', '"a query is active, and the device has no inheritedQueries (VUID-vkCmdExecuteCommands-commandBuffer-00101)");\n        return m;', '"a query is active, and the device has no inheritedQueries (VUID-vkCmdExecuteCommands-commandBuffer-00101)");'),
    ('queries: flags any, not all (passes)', '    if (a.occlusion && (a.occlusionFlags & ~s.occlusionFlags) != 0u)', '    if (a.occlusion && (a.occlusionFlags & s.occlusionFlags) == 0u && a.occlusionFlags != 0u)'),
    ('queries: statistics any, not all', '    if ((a.statistics & ~s.statistics) != 0u)', '    if ((a.statistics & s.statistics) == 0u && a.statistics != 0u)'),
    ('execute: empty allowed', '    if (secondaries.empty())\n        return Error(ErrorCode::InvalidArgument, "ExecuteSecondaries', '    if (false)\n        return Error(ErrorCode::InvalidArgument, "ExecuteSecondaries'),
    # ---- added for the FRG edition (13 November 2026): one for each rule that had none
    ('rendering: sType not set', 'VkCommandBufferInheritanceRenderingInfo i{}; i.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_INHERITANCE_RENDERING_INFO;', 'VkCommandBufferInheritanceRenderingInfo i{};'),
    ('info: a render pass named', '    i.occlusionQueryEnable = q.occlusion ? VK_TRUE : VK_FALSE; i.queryFlags = q.occlusionFlags; i.pipelineStatistics = q.statistics;\n    return i;', '    i.occlusionQueryEnable = q.occlusion ? VK_TRUE : VK_FALSE; i.queryFlags = q.occlusionFlags; i.pipelineStatistics = q.statistics;\n    i.renderPass = reinterpret_cast<VkRenderPass>(uintptr_t{1});\n    return i;'),
    ('begin: no inheritance outside rendering', '    return cb.Begin(usage, &info);\n}\nnamespace {\nstd::string FormatName', '    return cb.Begin(usage, rendering ? &info : nullptr);\n}\nnamespace {\nstd::string FormatName'),
    ('check: VUID named short', '(VUID-vkCmdExecuteCommands-flags-06024)', '(flags-06024)'),
    ('check: pairing after a count mismatch', ' (VUID-vkCmdExecuteCommands-colorAttachmentCount-06027)");\n    else\n        for', ' (VUID-vkCmdExecuteCommands-colorAttachmentCount-06027)");\n        for'),
    ('check: stencil before depth (passes)', '    if (p.depthFormat != VK_FORMAT_UNDEFINED && p.depthFormat != s.depthFormat)\n        m.push_back("depth: the secondary was told " + FormatName(s.depthFormat) + ", the rendering has " + FormatName(p.depthFormat) +\n                    " (VUID-vkCmdExecuteCommands-pDepthAttachment-06029)");\n    if (p.stencilFormat != VK_FORMAT_UNDEFINED && p.stencilFormat != s.stencilFormat)\n        m.push_back("stencil: the secondary was told " + FormatName(s.stencilFormat) + ", the rendering has " + FormatName(p.stencilFormat) +\n                    " (VUID-vkCmdExecuteCommands-pStencilAttachment-06030)");\n', '    if (p.stencilFormat != VK_FORMAT_UNDEFINED && p.stencilFormat != s.stencilFormat)\n        m.push_back("stencil: the secondary was told " + FormatName(s.stencilFormat) + ", the rendering has " + FormatName(p.stencilFormat) +\n                    " (VUID-vkCmdExecuteCommands-pStencilAttachment-06030)");\n    if (p.depthFormat != VK_FORMAT_UNDEFINED && p.depthFormat != s.depthFormat)\n        m.push_back("depth: the secondary was told " + FormatName(s.depthFormat) + ", the rendering has " + FormatName(p.depthFormat) +\n                    " (VUID-vkCmdExecuteCommands-pDepthAttachment-06029)");\n'),
    ('queries: nothing active, still checked', '    if (!a.occlusion && a.statistics == 0u) return m;\n', ''),
    ('queries: occlusionQueryEnable not checked', '    if (a.occlusion && !s.occlusion)\n        m.push_back', '    if (false)\n        m.push_back'),
    ('queries: flags not checked', '    if (a.occlusion && (a.occlusionFlags & ~s.occlusionFlags) != 0u)', '    if (false)'),
    ('queries: flags without an occlusion query (passes)', '    if (a.occlusion && (a.occlusionFlags & ~s.occlusionFlags) != 0u)', '    if ((a.occlusionFlags & ~s.occlusionFlags) != 0u)'),
    ('execute: one secondary only', '    vkCmdExecuteCommands(primary, uint32_t(secondaries.size()), secondaries.data());', '    vkCmdExecuteCommands(primary, 1u, secondaries.data());'),
]
for name, a, b in M: assert REF.count(a) == 1, (name, REF.count(a))
if os.environ.get('DRYRUN'):
    print(f'{len(M)} mutations of refimpl.cpp: every search string found exactly once'); sys.exit(0)

W = Path(tempfile.mkdtemp(prefix='mut61-'))
shutil.copytree(C / 'frg', W / 'frg', ignore=shutil.ignore_patterns('build'))
for d in ('lessons', 'apps', 'progress'): (W / d).mkdir()
shutil.copytree(C / 'tools' / 'course', W / 'tools' / 'course')
for f in (C / 'lessons').glob('*.html'): (W / 'lessons' / f.name).touch()
for f in (W / 'frg' / 'src').rglob('*.cpp'): f.unlink()
for f in (H / 'include').rglob('*.hpp'):                       # the reference's headers, its templates written in
    (W / 'frg' / 'include' / f.relative_to(H / 'include')).parent.mkdir(parents=True, exist_ok=True)
    shutil.copy(f, W / 'frg' / 'include' / f.relative_to(H / 'include'))
if os.environ.get('UNGUARDED'):                               # the two guards made to find nothing, in the copy only
    T = W / 'frg' / 'tests' / 'Test61Secondary.cpp'
    text = T.read_text(encoding='utf-8')
    for a, b in [('    std::string ContinueProblem()\n    {\n', '    std::string ContinueProblem()\n    {\n        return "";\n'),
                 ('std::string InheritanceProblem()\n{\n', 'std::string InheritanceProblem()\n{\n    return "";\n')]:
        assert text.count(a) == 1, a
        text = text.replace(a, b)
    T.write_text(text, encoding='utf-8')
# As from a Windows prompt: Git's Unix folders off PATH, or `find` and `sort` in the .bat resolve to the Unix tools.
PATH = [p for p in os.environ['PATH'].split(os.pathsep)
        if not any(s in p.lower().replace('\\', '/') + '/' for s in ('/git/usr/', '/git/mingw64/', '/git/bin/'))]
env = {**os.environ, 'PATH': os.pathsep.join(PATH), 'FRG_NO_RECORD': '1'}
KEEP = Path(os.environ['KEEP']) if os.environ.get('KEEP') else None
if KEEP: KEEP.mkdir(parents=True, exist_ok=True)
CRASH = re.compile(r'(?i)crash|exception|violation|divide|0xc0')


def run(ref):
    (W / 'frg' / 'src' / 'Reference.cpp').write_text(ref, encoding='utf-8')
    p = subprocess.Popen(['cmd', '/c', str(W / 'frg' / 'TestEngine.bat'), '61'], cwd=W / 'frg', stdout=subprocess.PIPE,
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


def keep(number, lines):
    if KEEP:
        (KEEP / f'{number:02d}.txt').write_text(''.join(l.replace(str(W), '<copy>') + '\n' for l in lines), encoding='utf-8')


ONLY = os.environ.get('ONLY', '')
k, n = (int(x) for x in os.environ.get('PART', '1/1').split('/'))
CHOSEN = [(i, name, a, b) for i, (name, a, b) in enumerate(M) if not ONLY or name in ONLY.split('|')]
JOBS = [(place + 1 if ONLY else i + 1, name, a, b) for place, (i, name, a, b) in enumerate(CHOSEN) if place % n == k - 1]
if k == 1:
    v, p, f, lines = run(REF)
    keep(0, lines)
    print(f'{"unchanged":52s} {p}  {f}', flush=True)
for number, name, a, b in JOBS:
    v, p, f, lines = run(REF.replace(a, b))
    keep(number, lines)
    print(f'{name:52s} {v} {p}  {f}', flush=True)
    if p.startswith('the run crashed') or any(x.startswith('CRASHED') for x in f):
        for l in lines:
            if CRASH.search(l) and not l.startswith('  FAILED') and not l.startswith('  CRASHED'):
                print(f'    | {l.strip()}', flush=True)
shutil.rmtree(W, ignore_errors=True)
