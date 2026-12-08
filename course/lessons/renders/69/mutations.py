# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 69's mutations: each one change to the reference engine's Lesson 69 code (refimpl.cpp), a mistake against one
rule of Steps 8 to 11; each name starts with the number of the step whose rule it breaks. Test69Events.cpp must catch
every one, except those marked (passes): the ones the page says no test can see ("checked only by reading").
    python mutations.py <your course folder> > mutations.out      (Git Bash or cmd; TestEngine.bat finds cl)
Needs the reference engine (MAINTAINERS/engine_reference: not in your copy); mutations.out is its run.
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), as TestEngine.bat builds: cl, /W3. Two of the
14 tests need a GPU: here lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, with validation layer 1.4.357.
A mutation is a (name, search, replace) triple, or (name, [(search, replace), ...]) for one made of several changes,
applied in order.
Each mutation edits refimpl.cpp, puts it in a copy of the course's frg/ as its only source (src/Reference.cpp), and
runs TestEngine.bat 69 there, as the learner runs it from a Windows prompt (Git's Unix tools off PATH). The reference's
headers are copied over the course's once, before the first run. TestEngine.bat builds every file again on each run. A
run still going after LIMIT seconds is ended with taskkill /T /F, and what it printed up to then is reported.
"09 set: nothing recorded" ends its run: with the layer on, the GPU test fails at once (the tests' messenger stops the
submit); where the submit goes through, the test ends the whole run after five seconds, before the summary.
ONLY='name|name' runs only those (a name that matches none runs only "unchanged"). PART=k/n runs every n-th mutation
from the k-th (part 1 also runs "unchanged"). DRYRUN=1 checks every search string and stops before any compile.
KEEP=DIR writes what each run printed to DIR/<name>.txt.
Each search string must occur exactly once in refimpl.cpp.
Verdicts: CAUGHT (a test fails or crashes, or the whole run crashes or stops), MISSED (every test passes), WAITS (a
function is still to write), NOT BUILT (the mutation itself is wrong), NO COUNT (no summary line: nothing to count).
Moved to Windows on 8 December 2026, the list of mutations unchanged."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path

C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
REF = (H / 'refimpl.cpp').read_text(encoding='utf-8')
LIMIT = 900   # seconds: a run builds every file again first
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

W = Path(tempfile.mkdtemp(prefix='mut69-'))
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
KEEP = Path(os.environ['KEEP']) if os.environ.get('KEEP') else None
if KEEP: KEEP.mkdir(parents=True, exist_ok=True)
CRASH = re.compile(r'(?i)crash|exception|violation|divide|0xc0')


def run(ref):
    (W / 'frg' / 'src' / 'Reference.cpp').write_text(ref, encoding='utf-8')
    p = subprocess.Popen(['cmd', '/c', str(W / 'frg' / 'TestEngine.bat'), '69'], cwd=W / 'frg', stdout=subprocess.PIPE,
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
    if passing == 'no summary' and failed: passing = f'no summary: the run stopped, exit {p.returncode}'
    if stopped: passing = f'stopped with taskkill after {LIMIT} s; {passing}'
    verdict = 'CAUGHT' if failed else 'WAITS' if any('waiting for functions' in l for l in lines) else \
              'MISSED' if passing != 'no summary' else 'NO COUNT'
    return verdict, passing.split('.')[0], failed, lines


ONLY = os.environ.get('ONLY', '')
k, n = (int(x) for x in os.environ.get('PART', '1/1').split('/'))
JOBS = [m for i, m in enumerate(M) if i % n == k - 1 and (not ONLY or m[0] in ONLY.split('|'))]
if k == 1:
    v, p, f, _ = run(REF)
    print(f'{"unchanged":56s} {p}  {f}', flush=True)
for m in JOBS:
    v, p, f, lines = run(mutate(m))
    if KEEP:
        (KEEP / (re.sub(r'[^A-Za-z0-9]+', '_', m[0]).strip('_') + '.txt')).write_text(
            ''.join(l.replace(str(W), '<copy>') + '\n' for l in lines), encoding='utf-8')
    print(f'{m[0]:56s} {v} {p}  {f}', flush=True)
    if p.startswith('the run crashed') or any(x.startswith('CRASHED') for x in f):
        for l in lines:
            if CRASH.search(l) and not l.startswith('  FAILED') and not l.startswith('  CRASHED'):
                print(f'    | {l.strip()}', flush=True)
shutil.rmtree(W, ignore_errors=True)
