# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 61's mutations: each one change to the reference engine's Lesson 61 code; Test61Secondary.cpp must catch every
one not marked "(passes)".
    python3 mutations.py COURSE > mutations.out
The tests (TestMain, TestCraft, Test61Secondary) are compiled once, before the loop; refimpl.cpp is compiled as
lessonkit/fastref.py's pieces, so a mutation recompiles only the piece it changed, then everything is linked and run,
one mutation at a time. The flags are the earlier runner's (-O0: the tests' results do not depend on the optimisation).
ONLY='name|name' runs only those (with "unchanged"); DRYRUN=1 only counts the search strings
(python3 /home/you/frgtools/mutcheck.py 61 does the same without running anything). KEEP=dir keeps each run's whole
test output, as dir/NN.txt (00 the unchanged run, then the mutations in order), so a reason can be read, not inferred.
UNGUARDED=1 runs the tests with their two guards (ContinueProblem, InheritanceProblem) made to find nothing, to see what
the mistakes they catch first do without them (Step 8's note): python3 mutations.py COURSE > unguarded.out with
UNGUARDED=1 ONLY='rendering: formats pointer lost|rendering: samples lost|begin: no RENDER_PASS_CONTINUE|
begin: rendering not passed|info: a render pass named'; this output has only the test names, and the layer's own words
for why each fails are in the kept runs (KEEP=renders/unguarded-runs; the guarded runs are in renders/mutation-runs).
A mutation is CAUGHT when a test fails and the run completes (its passing count plus its FAILED lines make every test);
CRASHED when tests are missing from the count, because the process died (an abort, a crash) and took the tests after
it with it; MISSED when nothing failed; BUILD FAILED when it does not compile.
A name ending "(passes)" breaks a rule no test of this lesson can see: the page says "checked only by reading it", and
the run shows that the tests pass. The last eleven were added for the FRG edition (13 November 2026), one for each rule
that had none."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path
sys.path.insert(0, 'MAINTAINERS/lessonkit')
import fastref

C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
REF = (H / 'refimpl.cpp').read_text()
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
for name, a, b in M: assert REF.count(a) == 1, (name, a[:60], REF.count(a))
if os.environ.get('DRYRUN'):
    print(f'{len(M)} mutations of refimpl.cpp: every search string found exactly once'); sys.exit(0)

W = Path(tempfile.mkdtemp())
shutil.copytree(C / 'frg' / 'include', W / 'include')
for f in (H / 'include').rglob('*.hpp'): shutil.copy(f, W / 'include' / f.relative_to(H / 'include'))
FRG = C / 'frg'
FLAGS = ['-std=c++20', '-O0', '-I', str(W / 'include'), '-I', 'third_party', '-I', 'tests', '-DFRG_HAS_SHADERC=1']
LIBS = ['-lshaderc', '-pthread', '-lvulkan']
env = {**os.environ, 'FRG_NO_RECORD': '1'}
TESTS = []                                            # compiled once: no mutation touches them
GUARDS = [('    std::string ContinueProblem()\n    {\n', '    std::string ContinueProblem()\n    {\n        return "";\n'),
          ('std::string InheritanceProblem()\n{\n', 'std::string InheritanceProblem()\n{\n    return "";\n')]
for t in ('TestMain', 'TestCraft', 'Test61Secondary'):
    o = W / f'{t}.o'; src = f'tests/{t}.cpp'
    if os.environ.get('UNGUARDED') and t == 'Test61Secondary':
        text = (FRG / src).read_text()
        for a, b in GUARDS: assert text.count(a) == 1, a; text = text.replace(a, b)
        src = str(W / f'{t}.unguarded.cpp'); Path(src).write_text(text)   # its includes come from -I tests
    subprocess.run(['g++', *FLAGS, '-c', src, '-o', str(o)], cwd=FRG, check=True)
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
        return 'TIMED OUT after 600 s', []
    if os.environ.get('KEEP'):
        K = Path(os.environ['KEEP']); K.mkdir(parents=True, exist_ok=True)
        (K / f'{len(list(K.glob("*.txt"))):02d}.txt').write_text(r.stdout + r.stderr)
    lines = r.stdout.splitlines()
    passing = next((l.strip() for l in lines if re.match(r'^\s*\d+ of \d+ passing', l)), '?')
    return passing, [l.strip() for l in lines if l.strip().startswith('FAILED')]


def verdict(p, f):
    if p == 'BUILD FAILED': return 'BUILD FAILED'
    m = re.match(r'(\d+) of (\d+) passing', p)
    whole = bool(m) and int(m.group(1)) + len(f) == int(m.group(2))
    if not whole: return 'CRASHED'
    return 'CAUGHT' if f else 'MISSED'


p, f = run(REF)
print(f'{"unchanged":52s} {p.split(".")[0]}  {f}', flush=True)
ONLY = os.environ.get('ONLY', '')   # 'a|b': run only these, for a quick check
for name, a, b in M:
    if ONLY and name not in ONLY.split('|'): continue
    p, f = run(REF.replace(a, b))
    v = verdict(p, f)
    print(f'{name:52s} {v} {p.split(".")[0] if v != "BUILD FAILED" else ""}  {f}', flush=True)
shutil.rmtree(W)
shutil.rmtree(fastref.CACHE / 'obj' / fastref._sha(' '.join(FLAGS) + '|' + str(FRG)), ignore_errors=True)   # this run's objects
