# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 100's mutations: each one change to the reference engine's Lesson 100 code; Test100DynamicState.cpp must catch
every one not marked "(passes)".
    python3 mutations.py COURSE > mutations.out
The tests (TestMain, TestCraft, Test100DynamicState) are compiled once, before the loop; refimpl.cpp is compiled as
lessonkit/fastref.py's pieces, so a mutation recompiles only the piece it changed, then everything is linked and run,
one mutation at a time. The flags are the earlier runner's (-O0: the tests' results do not depend on the optimisation).
ONLY='name|name' runs only those (with "unchanged"); python3 /home/you/frgtools/mutcheck.py 100 counts the search
strings without running anything.
A mutation is CAUGHT when a test fails and the run completes (its passing count plus its FAILED lines make every test);
CRASHED when tests are missing from the count, because the process died (an abort, a crash) and took the tests after
it with it; MISSED when nothing failed; BUILD FAILED when it does not compile.
A name ending "(passes)" breaks a rule no test of this lesson can see: the page says "checked only by reading it", and
the run shows that the tests pass. The last six were added for the FRG edition (13 November 2026), one for each rule
that had none.
22 November 2026: run after `source /opt/vulkan14/env.sh` (validation layer 1.4.357, lavapipe); two names now say their
change ("support: core always false", "support: unrestricted never read"); "dynamics: line width for the topology"
replaces "dynamics: five", which put the viewport in the list a second time; "record: cull mode fixed" is new.
26 November 2026: "record: stencil never recorded" is new, with the stencil test (a DrawState's optional stencil)."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path
sys.path.insert(0, 'MAINTAINERS/lessonkit')
import fastref

C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
REF = (H / 'refimpl.cpp').read_text()
M = [
    ('support: core always false', '    support.core13 = properties.apiVersion >= VK_API_VERSION_1_3;', '    support.core13 = false;'),
    ('support: extension never found', '        if (std::strcmp(e.extensionName, VK_EXT_EXTENDED_DYNAMIC_STATE_3_EXTENSION_NAME) == 0) support.extension3 = true;', '        (void)e;'),
    ('support: unrestricted never read', '    support.topologyUnrestricted = limits.dynamicPrimitiveTopologyUnrestricted == VK_TRUE;', '    support.topologyUnrestricted = false;'),
    ('mirrors: one column wrong', '    const float a = m[0], b = m[4], c = m[8];', '    const float a = m[0], b = m[1], c = m[2];'),
    ('mirrors: translation read', '    const float g = m[2], h = m[6], i = m[10];', '    const float g = m[12], h = m[13], i = m[14];'),
    ('mirrors: at or below 0', '    return determinant < 0.0f;', '    return determinant <= 0.0f;'),
    ('mirrors: sign of x only', '    return determinant < 0.0f;', '    return a < 0.0f;'),
    ('front face: never turned', '    if (!mirrors) return modelFront;\n    return modelFront == VK_FRONT_FACE_COUNTER_CLOCKWISE ? VK_FRONT_FACE_CLOCKWISE : VK_FRONT_FACE_COUNTER_CLOCKWISE;', '    (void)mirrors;\n    return modelFront;'),
    ('front face: always clockwise when mirrored', '    return modelFront == VK_FRONT_FACE_COUNTER_CLOCKWISE ? VK_FRONT_FACE_CLOCKWISE : VK_FRONT_FACE_COUNTER_CLOCKWISE;', '    return VK_FRONT_FACE_CLOCKWISE;'),
    ('bind: static never invalidates', '    std::erase_if(valid_, [&](VkDynamicState s) { return !Has(dynamic_, s); });', ''),
    ('bind: everything invalidated', '    std::erase_if(valid_, [&](VkDynamicState s) { return !Has(dynamic_, s); });', '    valid_.clear();'),
    ('bind: since-bind kept', '    sinceBind_.clear();\n}', '}'),
    ('set: not valid', '    if (!Has(valid_, state)) valid_.push_back(state);', ''),
    ('check: no pipeline allowed', '        problems.push_back("no pipeline is bound");\n        return problems;', '        return problems;'),
    ('check: missing not reported', '        if (!Has(valid_, s))\n', '        if (false)\n'),
    ('check: 08608 not reported', '        if (!Has(dynamic_, s))\n            problems.push_back(Named(s) + " was set', '        if (false)\n            problems.push_back(Named(s) + " was set'),
    ('check: wrong VUID for the front face', '        case VK_DYNAMIC_STATE_FRONT_FACE: return " (VUID-vkCmdDraw-None-07841)";', '        case VK_DYNAMIC_STATE_FRONT_FACE: return " (VUID-vkCmdDraw-None-07840)";'),
    ('dynamics: line width for the topology', '    return {VK_DYNAMIC_STATE_CULL_MODE,         VK_DYNAMIC_STATE_FRONT_FACE,         VK_DYNAMIC_STATE_PRIMITIVE_TOPOLOGY,', '    return {VK_DYNAMIC_STATE_CULL_MODE,         VK_DYNAMIC_STATE_FRONT_FACE,         VK_DYNAMIC_STATE_LINE_WIDTH,'),
    ('record: cull mode fixed', '    vkCmdSetCullMode(cmd, state.cullMode);', '    vkCmdSetCullMode(cmd, VK_CULL_MODE_BACK_BIT);'),
    ('record: front face fixed', '    vkCmdSetFrontFace(cmd, state.frontFace);', '    vkCmdSetFrontFace(cmd, VK_FRONT_FACE_COUNTER_CLOCKWISE);'),
    ('record: depth test always on', '    vkCmdSetDepthTestEnable(cmd, state.depthTest ? VK_TRUE : VK_FALSE);', '    vkCmdSetDepthTestEnable(cmd, VK_TRUE);'),
    ('record: tracker not told', '        for (const VkDynamicState s : DrawStateDynamics()) tracker->Set(s);', '        (void)tracker;'),
    ('record: depth write from the test', '    vkCmdSetDepthWriteEnable(cmd, state.depthWrite ? VK_TRUE : VK_FALSE);', '    vkCmdSetDepthWriteEnable(cmd, state.depthTest ? VK_TRUE : VK_FALSE);'),
    ('record: depth write always on', '    vkCmdSetDepthWriteEnable(cmd, state.depthWrite ? VK_TRUE : VK_FALSE);', '    vkCmdSetDepthWriteEnable(cmd, VK_TRUE);'),
    ('record: compare op always LESS', '    vkCmdSetDepthCompareOp(cmd, state.depthCompare);', '    vkCmdSetDepthCompareOp(cmd, VK_COMPARE_OP_LESS);'),
    ('record: topology always a list', '    vkCmdSetPrimitiveTopology(cmd, state.topology);', '    vkCmdSetPrimitiveTopology(cmd, VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST);'),
    ('set: since the bind not each once', '    if (!Has(sinceBind_, state)) sinceBind_.push_back(state);', '    sinceBind_.push_back(state);'),
    ('name: front face missing', '        case VK_DYNAMIC_STATE_FRONT_FACE: return "VK_DYNAMIC_STATE_FRONT_FACE";\n', ''),
    ('name: depth compare missing', '        case VK_DYNAMIC_STATE_DEPTH_COMPARE_OP: return "VK_DYNAMIC_STATE_DEPTH_COMPARE_OP";\n', ''),
    ('record: stencil never recorded', '    if (state.stencil)\n        RecordStencilState(cmd, *state.stencil, tracker);', '    (void)0;'),
    # added for the FRG edition (13 November 2026), one for each rule that had none
    ('support: polygon mode never read', '    support.polygonMode = features.extendedDynamicState3PolygonMode == VK_TRUE;', '    support.polygonMode = false;'),
    ('support: structures chained without it (passes)', '    if (!support.extension3) return support;\n', ''),
    ('check: no pipeline, then the rest too (passes)', '        problems.push_back("no pipeline is bound");\n        return problems;', '        problems.push_back("no pipeline is bound");'),
    ('name: another state without its number (passes)', '        default: return "dynamic state " + std::to_string(int(s));', '        default: return "dynamic state";'),
    ('check: the 08608 lines first (passes)',
     '    for (const VkDynamicState s : dynamic_)\n        if (!Has(valid_, s))\n            problems.push_back(Named(s) + " is dynamic in the bound pipeline and has no value set" + MissingVuid(s));\n    for (const VkDynamicState s : sinceBind_)\n        if (!Has(dynamic_, s))\n            problems.push_back(Named(s) + " was set, but the bound pipeline has it static (VUID-vkCmdDraw-None-08608)");',
     '    for (const VkDynamicState s : sinceBind_)\n        if (!Has(dynamic_, s))\n            problems.push_back(Named(s) + " was set, but the bound pipeline has it static (VUID-vkCmdDraw-None-08608)");\n    for (const VkDynamicState s : dynamic_)\n        if (!Has(valid_, s))\n            problems.push_back(Named(s) + " is dynamic in the bound pipeline and has no value set" + MissingVuid(s));'),
    ('dynamics: another order (passes)', '    return {VK_DYNAMIC_STATE_CULL_MODE,         VK_DYNAMIC_STATE_FRONT_FACE,', '    return {VK_DYNAMIC_STATE_FRONT_FACE,         VK_DYNAMIC_STATE_CULL_MODE,'),
]
for name, a, b in M: assert REF.count(a) == 1, name

W = Path(tempfile.mkdtemp())
shutil.copytree(C / 'frg' / 'include', W / 'include')
for f in (H / 'include').rglob('*.hpp'): shutil.copy(f, W / 'include' / f.relative_to(H / 'include'))
FRG = C / 'frg'
FLAGS = ['-std=c++20', '-O0', '-I', str(W / 'include'), '-I', 'third_party', '-I', 'tests', '-DFRG_HAS_SHADERC=1']
LIBS = ['-lshaderc', '-pthread', '-lvulkan']
env = {**os.environ, 'FRG_NO_RECORD': '1'}
TESTS = []                                            # compiled once: no mutation touches them
for t in ('TestMain', 'TestCraft', 'Test100DynamicState'):
    o = W / f'{t}.o'
    subprocess.run(['g++', *FLAGS, '-c', f'tests/{t}.cpp', '-o', str(o)], cwd=FRG, check=True)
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
    lines = r.stdout.splitlines()
    passing = next((l.strip() for l in lines if re.match(r'^\s*\d+ of \d+ passing', l)), '?')
    return passing, [l.strip() for l in lines if l.strip().startswith('FAILED')]


def verdict(p, f):
    if p == 'BUILD FAILED': return 'BUILD FAILED'
    if p.startswith('TIMED OUT'): return p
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
    shown = p.split(".")[0] if v in ('CAUGHT', 'MISSED', 'CRASHED') else ''
    print(f'{name:52s} {v} {shown}  {f}', flush=True)
shutil.rmtree(W)
shutil.rmtree(fastref.CACHE / 'obj' / fastref._sha(' '.join(FLAGS) + '|' + str(FRG)), ignore_errors=True)   # this run's objects
