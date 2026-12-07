# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 41's mutations: each one change to the reference engine's BindlessIndexAllocator (refimpl.cpp), the mistake a
rule of the page talks about, and whether Test41Bindless.cpp catches it.
    python mutations.py <your course folder> > mutations.out      (Git Bash or cmd; TestEngine.bat finds cl)
Needs the reference engine (MAINTAINERS/engine_reference: not in your copy).
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 and Mesa's lavapipe,
`llvmpipe (LLVM 21.1.7, 256 bits)`, as TestEngine.bat builds: cl, /W3.
Each mutation edits refimpl.cpp, puts it in a copy of the course's frg/ as its only source (src/Reference.cpp), and
runs TestEngine.bat 41 there, as the learner runs it from a Windows prompt (Git's Unix tools off PATH). TestEngine.bat
builds every file again on each run. A run still going after LIMIT seconds is ended with taskkill /T /F, and what it
printed up to then is reported. ONLY='name|name' runs only those (a name that matches none runs only "unchanged").
PART=k/n runs every n-th mutation from the k-th (part 1 also runs "unchanged"). DRYRUN=1 checks every search string
and stops before any compile. Each search string must occur exactly once in refimpl.cpp.
Verdicts: CAUGHT (a test fails or crashes, or the whole run crashes), MISSED (every test passes), WAITS (a function is
still to write), NOT BUILT (cl refuses the mutation; its first error follows), NO COUNT (no summary line: nothing to
count). A name ending "(passes)" is a mistake the page says no test can see: the page says "checked only by reading
it", and the run shows that the tests pass. Moved to Windows on 7 December 2026, the list of mutations unchanged."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path

C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
SRC = (H / 'refimpl.cpp').read_text(encoding='utf-8')
LIMIT = 900   # seconds: a run builds every file again first
# (name, [(search, replacement), ...])
M = [
    # ---- Step 8: the constructor and the counts
    ('constructor: framesInFlight not kept (the header\'s 2 stays)',
     [('    : capacity_{cap}, framesInFlight_{fif}, held_(cap, false) {}', '    : capacity_{cap}, held_(cap, false) {}')]),
    ('constructor: held_ in braces, a list of two bools',
     [('    : capacity_{cap}, framesInFlight_{fif}, held_(cap, false) {}', '    : capacity_{cap}, framesInFlight_{fif}, held_{cap, false} {}')]),
    ('Pending counts the free list',
     [('uint32_t BindlessIndexAllocator::Pending() const noexcept {\n    return static_cast<uint32_t>(pending_.size()); }',
       'uint32_t BindlessIndexAllocator::Pending() const noexcept {\n    return static_cast<uint32_t>(free_.size()); }')]),
    ('InUse counts the slots ever handed out',
     [('uint32_t BindlessIndexAllocator::InUse() const noexcept { return inUse_; }',
       'uint32_t BindlessIndexAllocator::InUse() const noexcept { return nextUnused_; }')]),
    # ---- Step 9: Acquire
    ('Acquire: a slot never handed out before the free list',
     [('    if (!free_.empty()) { i = free_.back(); free_.pop_back(); }\n    else if (nextUnused_ < capacity_) { i = nextUnused_++; }\n',
       '    if (nextUnused_ < capacity_) { i = nextUnused_++; }\n    else if (!free_.empty()) { i = free_.back(); free_.pop_back(); }\n')]),
    ('Acquire: new slots from 1', [('{ i = nextUnused_++; }', '{ i = ++nextUnused_; }')]),
    ('Acquire: a freed slot left on the free list', [('{ i = free_.back(); free_.pop_back(); }', '{ i = free_.back(); }')]),
    ('Acquire: a full table hands out the slot past the end',
     [('    else return std::nullopt;\n    held_[i] = true;', '    else return capacity_;\n    held_[i] = true;')]),
    ('Acquire: the slot not marked as held',
     [('    held_[i] = true;\n    ++inUse_;\n    return i;', '    ++inUse_;\n    return i;')]),
    # ---- Step 10: Release
    ('Release: a slot not in use accepted',
     [('    if (index >= capacity_ || !held_[index]) return false;', '    if (index >= capacity_) return false;')]),
    ('Release: held_ asked before the range (passes)',
     [('    if (index >= capacity_ || !held_[index]) return false;', '    if (!held_[index] || index >= capacity_) return false;')]),
    ('Release: InUse not counted down', [('    held_[index] = false;\n    --inUse_;', '    held_[index] = false;')]),
    ('Release: always pending, even with 0 frames in flight',
     [('    if (frame_ >= frame_ + framesInFlight_) free_.push_back(index);   // the rule EndFrame applies: true only for 0\n    else pending_.push_back(PendingSlot{index, frame_});',
       '    pending_.push_back(PendingSlot{index, frame_});')]),
    ('Release: released on frame 0, whatever the frame (passes)',
     [('pending_.push_back(PendingSlot{index, frame_});', 'pending_.push_back(PendingSlot{index, 0u});')]),
    # ---- Step 11: EndFrame
    ('EndFrame: the frame counted after the comparison',
     [('    ++frame_;\n    std::vector<PendingSlot> still;\n    for (const auto& p : pending_) {\n        if (frame_ >= p.releasedOnFrame + framesInFlight_) free_.push_back(p.index);\n        else still.push_back(p);\n    }\n    pending_.swap(still);\n',
       '    std::vector<PendingSlot> still;\n    for (const auto& p : pending_) {\n        if (frame_ >= p.releasedOnFrame + framesInFlight_) free_.push_back(p.index);\n        else still.push_back(p);\n    }\n    pending_.swap(still);\n    ++frame_;\n')]),
    ('EndFrame: > in place of >=',
     [('        if (frame_ >= p.releasedOnFrame + framesInFlight_) free_.push_back(p.index);',
       '        if (frame_ > p.releasedOnFrame + framesInFlight_) free_.push_back(p.index);')]),
    ('EndFrame: a safe slot lost, not put on the free list',
     [('        if (frame_ >= p.releasedOnFrame + framesInFlight_) free_.push_back(p.index);',
       '        if (frame_ >= p.releasedOnFrame + framesInFlight_) {}')]),
    ('EndFrame: inUse_ counted down again for a freed slot',
     [('        if (frame_ >= p.releasedOnFrame + framesInFlight_) free_.push_back(p.index);',
       '        if (frame_ >= p.releasedOnFrame + framesInFlight_) { free_.push_back(p.index); --inUse_; }')]),
    ('EndFrame: erasing while walking skips the next entry (passes)',
     [('    std::vector<PendingSlot> still;\n    for (const auto& p : pending_) {\n        if (frame_ >= p.releasedOnFrame + framesInFlight_) free_.push_back(p.index);\n        else still.push_back(p);\n    }\n    pending_.swap(still);\n',
       '    for (auto it = pending_.begin(); it != pending_.end(); ++it)          // the entry after an erased one is skipped\n'
       '        if (frame_ >= it->releasedOnFrame + framesInFlight_) { free_.push_back(it->index); it = pending_.erase(it); if (it == pending_.end()) break; }\n')]),
]
for name, pairs in M:
    for a, b in pairs: assert SRC.count(a) == 1, (name, SRC.count(a), a[:60])
if os.environ.get('DRYRUN'):
    print(f'{len(M)} mutations of refimpl.cpp: every search string found exactly once'); sys.exit(0)
W = Path(tempfile.mkdtemp(prefix='mut41-'))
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
    p = subprocess.Popen(['cmd', '/c', str(W / 'frg' / 'TestEngine.bat'), '41'], cwd=W / 'frg', stdout=subprocess.PIPE,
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
        log = W / 'frg' / 'build' / 'build.log'
        text = log.read_text(errors='replace').splitlines() if log.exists() else []
        err = next((re.sub(r'^.*\\frg\\', '', l.strip()) for l in lines + text if re.search(r'error C\d', l)), 'see build.log')
        return 'NOT BUILT', 'BUILD FAILED', [err[:240]], lines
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
    print(f'{"unchanged":64s} {p}  {f}', flush=True)
for name, pairs in JOBS:
    text = SRC
    for a, b in pairs: text = text.replace(a, b)
    v, p, f, lines = run(text)
    print(f'{name:64s} {v} {p}  {f}', flush=True)
    show = '.' if os.environ.get('SHOWALL') or v == 'NO COUNT' else \
           CRASH if p.startswith('the run crashed') or any(x.startswith('CRASHED') for x in f) else None
    if show:
        for l in lines:
            if re.search(show, l) and not l.startswith('  FAILED') and not l.startswith('  CRASHED'):
                print(f'    | {l.strip()}', flush=True)
shutil.rmtree(W, ignore_errors=True)
