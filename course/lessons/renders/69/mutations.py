# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 69's mutations: each one change to the reference engine's Lesson 69 code; Test69Events.cpp must catch every one
not marked "(passes)".
    python3 mutations.py COURSE > mutations.out
The tests (TestMain, TestCraft, Test69Events) are compiled once, before the loop; refimpl.cpp is compiled as
lessonkit/fastref.py's pieces, so a mutation recompiles only the piece it changed, then everything is linked and run.
The flags are the earlier runner's (-O0: the tests' results do not depend on the optimisation). ONLY='name|name' runs
only those (with "unchanged"); ENGINE_REFERENCE=folder reads refimpl.cpp from another folder; DRYRUN=1 only counts the search strings (python3 /home/you/frgtools/mutcheck.py 69
does the same without running anything).
Each name starts with the build step whose rule it breaks (FRG edition, 13 November 2026); the first twenty-two are the
earlier edition's, renamed. A mutation is a (name, search, replace) triple, or (name, [(search, replace), ...]) for one
made of several changes, applied in order.
A name ending "(passes)" breaks a rule no test of this lesson can see: the page says "checked only by reading it", and
the run shows that the tests pass. A run that stops before its summary (the GPU test ends the run when its commands
hang: "09 set: nothing recorded") prints "no summary: the run stopped, exit N"."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path
sys.path.insert(0, 'MAINTAINERS/lessonkit')
import fastref

C = Path(sys.argv[1]); H = Path(os.environ.get('ENGINE_REFERENCE', 'MAINTAINERS/engine_reference'))
REF = (H / 'refimpl.cpp').read_text()
M = [
    # ---- the earlier edition's twenty-two, renamed with their step
    ('08 event: not device-only (passes)', '    ci.flags = VK_EVENT_CREATE_DEVICE_ONLY_BIT;\n    VkEvent h = VK_NULL_HANDLE;', '    VkEvent h = VK_NULL_HANDLE;'),
    ('09 barrier: source access lost', 'm.srcStageMask = b.srcStage; m.srcAccessMask = b.srcAccess; m.dstStageMask = b.dstStage;', 'm.srcStageMask = b.srcStage; m.dstStageMask = b.dstStage;'),
    ('09 barrier: layouts swapped', '    m.oldLayout = b.oldLayout; m.newLayout = b.newLayout;\n    m.srcQueueFamilyIndex = m.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;\n    m.image = image;', '    m.oldLayout = b.newLayout; m.newLayout = b.oldLayout;\n    m.srcQueueFamilyIndex = m.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;\n    m.image = image;'),
    ('09 barrier: queue families 0', '    m.srcQueueFamilyIndex = m.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;\n    m.image = image;\n    m.subresourceRange = {aspect, 0u, VK_REMAINING_MIP_LEVELS', '    m.image = image;\n    m.subresourceRange = {aspect, 0u, VK_REMAINING_MIP_LEVELS'),
    ('09 barrier: one level', 'm.subresourceRange = {aspect, 0u, VK_REMAINING_MIP_LEVELS, 0u, VK_REMAINING_ARRAY_LAYERS};', 'm.subresourceRange = {aspect, 0u, 1u, 0u, VK_REMAINING_ARRAY_LAYERS};'),
    ('09 info: count lost', '    d.imageMemoryBarrierCount = uint32_t(barriers.size());\n    d.pImageMemoryBarriers = barriers.data();\n    return d;', '    d.pImageMemoryBarriers = barriers.data();\n    return d;'),
    ('10 check: wait without set allowed', '            if (!e.set) m.push_back("waits for event " + n + ", which nothing set before it: the GPU waits for ever");', '            if (false) m.push_back("waits for event " + n + ", which nothing set before it: the GPU waits for ever");'),
    ('10 check: info not compared', '            else if (e.info != s.info) m.push_back', '            else if (false) m.push_back'),
    ('10 check: set twice allowed', '            if (e.set) m.push_back("sets event " + n + " again before a reset");', '            if (false) m.push_back("sets event " + n + " again before a reset");'),
    ('10 check: reset ignored', '        case EventCommand::Reset:\n            e.set = false;\n            break;', '        case EventCommand::Reset:\n            break;'),
    ('10 check: info not kept', '            else { e.set = true; e.info = s.info; }', '            else { e.set = true; }'),
    ('10 check: resubmit ignored', '    if (resubmitted)\n        for (const auto& [id, e] : events)', '    if (false)\n        for (const auto& [id, e] : events)'),
    ('10 check: resubmit always', '    if (resubmitted)\n        for (const auto& [id, e] : events)', '    if (true)\n        for (const auto& [id, e] : events)'),
    ('10 check: one state for all', '        State& e = events[s.event];', '        State& e = events[0u];'),
    ('11 split: pass numbers, not positions', 'bool room = position[reader] > position[writer] + 1u;', 'bool room = reader > writer + 1u;'),
    ('11 split: adjacent split too', 'bool room = position[reader] > position[writer] + 1u;', 'bool room = position[reader] > position[writer];'),
    ('11 split: wraps when out of order', 'bool room = position[reader] > position[writer] + 1u;', 'bool room = position[reader] - position[writer] > 1u;'),
    ('11 split: work between ignored', '                        if (u.resource == res) room = false;', '                        if (false) room = false;'),
    ('11 split: resources unsorted', '            std::sort(resources.begin(), resources.end());\n', ''),
    ('09 set: nothing recorded', 'noexcept { vkCmdSetEvent2(cb, e.Handle(), &info); }', 'noexcept { (void)cb; (void)e; (void)info; }'),
    ('11 split: writers unsorted', '        std::sort(deps.begin(), deps.end(), [&](uint32_t x, uint32_t y) { return position[x] < position[y]; });\n', ''),
    ('11 split: read-read shared too', 'if (r.resource == w.resource && (r.access != Access::Read || w.access != Access::Read) &&', 'if (r.resource == w.resource &&'),
    # ---- FRG edition (13 November): one for each rule that had none
    ('08 a deleter without a device calls Vulkan (passes)', 'void Event::EventDeleter::operator()(VkEvent h) const noexcept { if (h && owner)', 'void Event::EventDeleter::operator()(VkEvent h) const noexcept { if (h)'),
    ('08 the failure names another call (passes)', 'Error e(ErrorCode::VulkanCallFailed, "vkCreateEvent", r);', 'Error e(ErrorCode::VulkanCallFailed, "vkCreateFence", r);'),
    ('08 Handle gives no handle', 'VkEvent Event::Handle() const noexcept { return event_.Get(); }', 'VkEvent Event::Handle() const noexcept { return VK_NULL_HANDLE; }'),
    ('09 the wait records nothing', '    vkCmdWaitEvents2(cb, 1u, &h, &info);\n', '    (void)h; (void)info;\n'),
    ('09 the reset at no stage', 'vkCmdResetEvent2(cb, e.Handle(), stage); }', 'vkCmdResetEvent2(cb, e.Handle(), VK_PIPELINE_STAGE_2_NONE); (void)stage; }'),
    ('10 both messages for an unset wait (passes)', '            else if (e.info != s.info) m.push_back', '            if (e.info != s.info) m.push_back'),
    ('10 a wait lowers the flag', ' with another dependency info than its set\'s");\n            break;', ' with another dependency info than its set\'s");\n            e.set = false;\n            break;'),
    ('10 the messages in reverse order (passes)', '    return m;\n}\n\nstd::vector<SplitPoint> PlanSplits', '    std::reverse(m.begin(), m.end());\n    return m;\n}\n\nstd::vector<SplitPoint> PlanSplits'),
    ('10 a second set replaces the info', '            else { e.set = true; e.info = s.info; }', '            e.set = true; e.info = s.info;'),
    ('11 writer and reader swapped', 'out.push_back(SplitPoint{writer, reader, res, room});', 'out.push_back(SplitPoint{reader, writer, res, room});'),
    ('11 only split edges planned', 'out.push_back(SplitPoint{writer, reader, res, room});', 'if (room) out.push_back(SplitPoint{writer, reader, res, room});'),
]

def pairs(m):
    return m[1] if isinstance(m[1], list) else [(m[1], m[2])]


def mutate(m):
    text = REF
    for a, b in pairs(m):
        assert text.count(a) == 1, (m[0], a[:60], text.count(a))
        text = text.replace(a, b)
    return text


for m in M: mutate(m)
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
for t in ('tests/TestMain.cpp', 'tests/TestCraft.cpp', 'tests/Test69Events.cpp'):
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
    passing = next((l.strip() for l in lines if re.match(r'^\s+\d+ of \d+ passing', l)), f'no summary: the run stopped, exit {r.returncode}')
    failed = [l.strip() for l in lines if l.strip().startswith(('FAILED', 'CRASHED'))]
    if not failed and r.returncode != 0: failed = [f'(the test program ended with exit code {r.returncode})']
    return passing, failed


p, f = run(REF)
print(f'{"unchanged":56s} {p.split(".")[0]}  {f}', flush=True)
ONLY = os.environ.get('ONLY', '')
for m in M:
    if ONLY and m[0] not in ONLY.split('|'): continue
    p, f = run(mutate(m))
    print(f'{m[0]:56s} {"CAUGHT" if f else "MISSED"} {p.split(".")[0]}  {f}', flush=True)
shutil.rmtree(W)
