# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 82's mutations: each one change to the reference engine's Lesson 82 code; Test82Indirect.cpp must catch every
one not marked "(passes)".
    python3 mutations.py COURSE > mutations.out
The tests (TestMain, TestCraft, Test82Indirect: 4 + 13 = 17 tests) are compiled once, before the loop, at -O0 as before
(the tests' results do not depend on the optimisation); refimpl.cpp is compiled as lessonkit/fastref.py's pieces, so a
mutation recompiles only the piece it changed, then everything is linked and run, one mutation at a time.
ONLY='name|name' runs only those (with "unchanged"). python3 /home/you/frgtools/mutcheck.py 82 counts the search
strings without running anything.
A mutation is CAUGHT when a test fails and the run completes (its passing count plus its FAILED lines make every test);
CRASHED when tests are missing from the count, because the process died (an abort, a crash, a time-out) and took the
tests after it with it; MISSED when nothing failed; BUILD FAILED when it does not compile. (A test skipped is not
counted: "limits: max 1" makes the last test skip, as its GPU then seems to allow fewer than 16 draws.)
Each name starts with the build step whose rule it breaks (FRG edition, 13 November 2026); the first twenty-four are the
earlier edition's, renamed. A name ending "(passes)" breaks a rule no test of this lesson can see: the page says "checked
only by reading it", and the run shows that the tests pass."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path
sys.path.insert(0, 'MAINTAINERS/lessonkit')
import fastref

C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
REF = (H / 'refimpl.cpp').read_text()
M = [
    ('7 limits: multi from first', '    return {features.multiDrawIndirect == VK_TRUE, features.drawIndirectFirstInstance == VK_TRUE,\n            properties.limits.maxDrawIndirectCount};', '    return {features.drawIndirectFirstInstance == VK_TRUE, features.drawIndirectFirstInstance == VK_TRUE,\n            properties.limits.maxDrawIndirectCount};'),
    ('7 limits: max 1', '            properties.limits.maxDrawIndirectCount};', '            1u};'),
    ('8 usage: not checked', '    if ((bufferUsage & VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT) == 0u)', '    if (false)'),
    ('8 offset: not checked', '    if (offset % 4u != 0u)\n        problems.push_back("an offset of " + std::to_string(offset) + ", not a multiple of 4" + vuid', '    if (false)\n        problems.push_back("an offset of " + std::to_string(offset) + ", not a multiple of 4" + vuid'),
    ('8 multi: one counted', '    if (drawCount > 1u && !limits.multiDrawIndirect)', '    if (drawCount > 0u && !limits.multiDrawIndirect)'),
    ('8 multi: not checked', '    if (drawCount > 1u && !limits.multiDrawIndirect)', '    if (false)'),
    ('8 max: not checked', '    if (drawCount > limits.maxDrawIndirectCount)', '    if (false)'),
    ('8 stride: for one draw too', '    if (drawCount > 1u && (stride % 4u != 0u || stride < commandSize))', '    if (stride % 4u != 0u || stride < commandSize)'),
    ('8 stride: size not checked', '    if (drawCount > 1u && (stride % 4u != 0u || stride < commandSize))', '    if (drawCount > 1u && stride % 4u != 0u)'),
    ('8 stride: four not checked', '    if (drawCount > 1u && (stride % 4u != 0u || stride < commandSize))', '    if (drawCount > 1u && stride < commandSize)'),
    ('8 size: strict', '    if (drawCount > 0u && bufferSize < needed)', '    if (drawCount > 0u && bufferSize <= needed)'),
    ('8 size: not checked', '    if (drawCount > 0u && bufferSize < needed)', '    if (false)'),
    ('8 size: no draws checked', '    if (drawCount > 0u && bufferSize < needed)', '    if (bufferSize < needed)'),
    ('8 size: 00488 always', '                           (drawCount > 1u ? (indexed ? "drawCount-00540)" : "drawCount-00488)")\n                                           : (indexed ? "drawCount-00539)" : "drawCount-00487)")));', '                           (indexed ? "drawCount-00540)" : "drawCount-00488)"));'),
    ('8 size: indexed as plain', '                           (drawCount > 1u ? (indexed ? "drawCount-00540)" : "drawCount-00488)")\n                                           : (indexed ? "drawCount-00539)" : "drawCount-00487)")));', '                           (drawCount > 1u ? "drawCount-00488)" : "drawCount-00487)"));'),
    ('8 stride: indexed as plain', '                           std::to_string(commandSize) + " bytes" + vuid + (indexed ? "drawCount-00528)" : "drawCount-00476)"));', '                           std::to_string(commandSize) + " bytes" + vuid + "drawCount-00476)");'),
    ('8 names: always vkCmdDrawIndirect', '    const bool indexed = commandSize == sizeof(VkDrawIndexedIndirectCommand);', '    const bool indexed = false;'),
    ('8 names: always indexed', '    const std::string vuid = indexed ? " (VUID-vkCmdDrawIndexedIndirect-" : " (VUID-vkCmdDrawIndirect-";', '    const std::string vuid = " (VUID-vkCmdDrawIndexedIndirect-";'),
    ('8 max: no VUID', '                           std::to_string(limits.maxDrawIndirectCount) + vuid + "drawCount-02719)");', '                           std::to_string(limits.maxDrawIndirectCount));'),
    ('9 first: feature ignored', '    if (limits.drawIndirectFirstInstance) return violations;   // any firstInstance is allowed', ''),
    ('9 first: zero reported', '        if (commands[i].firstInstance != 0u) violations.push_back(i);', '        if (commands[i].firstInstance != 1u) violations.push_back(i);'),
    ('9 build: firstInstance 0', '    for (uint32_t i = 0; i < count; ++i) commands[i] = {vertexCount, 1u, 0u, i};   // gl_InstanceIndex is i', '    for (uint32_t i = 0; i < count; ++i) commands[i] = {vertexCount, 1u, 0u, 0u};'),
    ('9 build: firstVertex i', '    for (uint32_t i = 0; i < count; ++i) commands[i] = {vertexCount, 1u, 0u, i};   // gl_InstanceIndex is i', '    for (uint32_t i = 0; i < count; ++i) commands[i] = {vertexCount, 1u, i, i};'),
    ('9 build: two instances', '    for (uint32_t i = 0; i < count; ++i) commands[i] = {vertexCount, 1u, 0u, i};   // gl_InstanceIndex is i', '    for (uint32_t i = 0; i < count; ++i) commands[i] = {vertexCount, 2u, 0u, i};'),
    # FRG edition (13 November 2026): one for each rule, or each part of a rule, that had none.
    ('7 limits: first negated', 'features.drawIndirectFirstInstance == VK_TRUE,\n            properties.limits.maxDrawIndirectCount};',
     'features.drawIndirectFirstInstance != VK_TRUE,\n            properties.limits.maxDrawIndirectCount};'),
    ('8 max: before 02718',
     '    if (drawCount > 1u && !limits.multiDrawIndirect)\n        problems.push_back(std::to_string(drawCount) + " draws without the multiDrawIndirect feature" + vuid + "drawCount-02718)");\n    if (drawCount > limits.maxDrawIndirectCount)\n        problems.push_back(std::to_string(drawCount) + " draws, above maxDrawIndirectCount, " +\n                           std::to_string(limits.maxDrawIndirectCount) + vuid + "drawCount-02719)");\n',
     '    if (drawCount > limits.maxDrawIndirectCount)\n        problems.push_back(std::to_string(drawCount) + " draws, above maxDrawIndirectCount, " +\n                           std::to_string(limits.maxDrawIndirectCount) + vuid + "drawCount-02719)");\n    if (drawCount > 1u && !limits.multiDrawIndirect)\n        problems.push_back(std::to_string(drawCount) + " draws without the multiDrawIndirect feature" + vuid + "drawCount-02718)");\n'),
    ('8 all: stop at the first', '        problems.push_back("the buffer was made without VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT" + vuid + "buffer-02709)");',
     '        return {"the buffer was made without VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT" + vuid + "buffer-02709)"};'),
    ('8 correct: stride against 20 always', '    if (drawCount > 1u && (stride % 4u != 0u || stride < commandSize))',
     '    if (drawCount > 1u && (stride % 4u != 0u || stride < sizeof(VkDrawIndexedIndirectCommand)))'),
    ('9 build: one more', '    std::vector<VkDrawIndirectCommand> commands(count);', '    std::vector<VkDrawIndirectCommand> commands(count + 1u);'),
]
for name, a, b in M: assert REF.count(a) == 1, (name, a[:60], REF.count(a))

W = Path(tempfile.mkdtemp())
shutil.copytree(C / 'frg' / 'include', W / 'include')
for f in (H / 'include').rglob('*.hpp'): shutil.copy(f, W / 'include' / f.relative_to(H / 'include'))
V = C / 'frg'
FLAGS = ['-std=c++20', '-O0', '-I', str(W / 'include'), '-I', 'third_party', '-I', 'tests', '-DFRG_HAS_SHADERC=1']
LIBS = ['-lshaderc', '-pthread', '-lvulkan']
env = {**os.environ, 'FRG_NO_RECORD': '1'}
TESTS = []                                            # compiled once: no mutation touches them
for t in ('TestMain', 'TestCraft', 'Test82Indirect'):
    subprocess.run(['g++', *FLAGS, '-c', f'tests/{t}.cpp', '-o', str(W / f'{t}.o')], cwd=V, check=True)
    TESTS.append(str(W / f'{t}.o'))


def errors(text):
    return [l for l in (text or '').splitlines() if 'error' in l][:2]


def run(src):
    try:
        objs = fastref.objects(src, FLAGS, cwd=V)      # only the piece a mutation changed is compiled again
    except subprocess.CalledProcessError as e:
        return 'BUILD FAILED', errors((e.output or '') + (e.stderr or ''))
    b = subprocess.run(['g++', *TESTS, *objs, '-o', str(W / 't'), *LIBS], cwd=V, capture_output=True, text=True)
    if b.returncode: return 'BUILD FAILED', errors(b.stderr)
    try:
        r = subprocess.run([str(W / 't'), '-r=plain'], cwd=V, capture_output=True, text=True, env=env, timeout=600)
    except subprocess.TimeoutExpired:
        return 'TIMED OUT after 600 s', ['(timed out)']
    lines = r.stdout.splitlines()
    passing = next((l.strip() for l in lines if 'passing' in l), '?')
    return passing, [l.strip() for l in lines if l.strip().startswith('FAILED')]


v = subprocess.run('vulkaninfo --summary 2>/dev/null | grep VK_LAYER_KHRONOS_validation', shell=True, capture_output=True, text=True)
print('the layer found: ' + ' '.join(v.stdout.split()), flush=True)    # the last test listens to it
p, f = run(REF)
print(f'{"unchanged":40s} {p.split(".")[0]}  {f}', flush=True)
ONLY = os.environ.get('ONLY', '')
for name, a, b in M:
    if ONLY and name not in ONLY.split('|'): continue
    p, f = run(REF.replace(a, b))
    if p == 'BUILD FAILED':
        print(f'{name:40s} BUILD FAILED  {f}', flush=True); continue
    m = re.match(r'(\d+) of (\d+) passing', p)
    whole = bool(m) and int(m.group(1)) + len(f) == int(m.group(2))
    print(f'{name:40s} {("CAUGHT" if whole else "CRASHED") if f or not whole else "MISSED"} {p.split(".")[0]}  {f}', flush=True)
shutil.rmtree(W)
shutil.rmtree(fastref.CACHE / 'obj' / fastref._sha(' '.join(FLAGS) + '|' + str(V)), ignore_errors=True)   # this run's objects
