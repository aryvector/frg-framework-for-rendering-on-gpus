# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 41's mutations: each one change to the reference engine's BindlessIndexAllocator, the mistake a rule of the
page talks about, and whether Test41Bindless.cpp catches it.
    python3 mutations.py COURSE > mutations.out
Each mutation edits refimpl.cpp, puts it in a copy of the course's frg/ as its only source (cut into pieces by
lessonkit/fastref.py, so that only the piece a mutation changed is compiled again), and runs ./TestEngine.sh 41 there.
A name ending "(passes)" is a mistake the page says no test can see; the rest are expected CAUGHT. A run still going
after LIMIT seconds is sent SIGINT and reported as stopped (none is meant to hang). ONLY='name|name' runs only those (a
name that matches none runs only "unchanged"). Each search string must occur exactly once in refimpl.cpp."""
import os, re, shutil, signal, subprocess, sys, tempfile
from pathlib import Path
sys.path.insert(0, 'MAINTAINERS/lessonkit'); import fastref
C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
SRC = {'refimpl.cpp': (H / 'refimpl.cpp').read_text(), 'ApiVersion.hpp': (H / 'include' / 'Devices' / 'ApiVersion.hpp').read_text()}
LIMIT = 900          # one piece compiled again, the link, and the 8 tests, on a busy machine
FIRST_LIMIT = 3600   # the first run compiles every piece and every test file


def pad(a, b):
    """b, with blank lines added so it has as many lines as a: the lines after it keep their numbers, and so every piece
    of fastref's after the one changed keeps its text (its #line) and is not compiled again."""
    assert b.count('\n') <= a.count('\n'), b
    return b + '\n' * (a.count('\n') - b.count('\n'))


# (name, [(search, replacement), ...], regex of output lines to show under the result, or None)
M = [
    # ---- Step 8: the constructor and the counts
    ('constructor: framesInFlight not kept (the header\'s 2 stays)',
     [('    : capacity_{cap}, framesInFlight_{fif}, held_(cap, false) {}', '    : capacity_{cap}, held_(cap, false) {}')], None),
    ('constructor: held_ in braces, a vector of two bools',
     [('    : capacity_{cap}, framesInFlight_{fif}, held_(cap, false) {}', '    : capacity_{cap}, framesInFlight_{fif}, held_{cap, false} {}')],
     r'narrow|error|warning'),
    ('Pending counts the free list',
     [('uint32_t BindlessIndexAllocator::Pending() const noexcept {\n    return static_cast<uint32_t>(pending_.size()); }',
       'uint32_t BindlessIndexAllocator::Pending() const noexcept {\n    return static_cast<uint32_t>(free_.size()); }')], None),
    ('InUse counts the slots ever handed out',
     [('uint32_t BindlessIndexAllocator::InUse() const noexcept { return inUse_; }',
       'uint32_t BindlessIndexAllocator::InUse() const noexcept { return nextUnused_; }')], None),
    # ---- Step 9: Acquire
    ('Acquire: a slot never handed out before the free list',
     [('    if (!free_.empty()) { i = free_.back(); free_.pop_back(); }\n    else if (nextUnused_ < capacity_) { i = nextUnused_++; }\n',
       '    if (nextUnused_ < capacity_) { i = nextUnused_++; }\n    else if (!free_.empty()) { i = free_.back(); free_.pop_back(); }\n')], None),
    ('Acquire: new slots from 1', [('{ i = nextUnused_++; }', '{ i = ++nextUnused_; }')], None),
    ('Acquire: a freed slot left on the free list', [('{ i = free_.back(); free_.pop_back(); }', '{ i = free_.back(); }')], None),
    ('Acquire: a full table hands out the slot past the end',
     [('    else return std::nullopt;\n    held_[i] = true;', '    else return capacity_;\n    held_[i] = true;')], None),
    ('Acquire: the slot not marked as held',
     [('    held_[i] = true;\n    ++inUse_;\n    return i;', '    ++inUse_;\n    return i;')], None),
    # ---- Step 10: Release
    ('Release: a slot not in use accepted',
     [('    if (index >= capacity_ || !held_[index]) return false;', '    if (index >= capacity_) return false;')], None),
    ('Release: held_ asked before the range (passes)',
     [('    if (index >= capacity_ || !held_[index]) return false;', '    if (!held_[index] || index >= capacity_) return false;')], None),
    ('Release: InUse not counted down', [('    held_[index] = false;\n    --inUse_;', '    held_[index] = false;')], None),
    ('Release: always pending, even with 0 frames in flight',
     [('    if (frame_ >= frame_ + framesInFlight_) free_.push_back(index);   // the rule EndFrame applies: true only for 0\n    else pending_.push_back(PendingSlot{index, frame_});',
       '    pending_.push_back(PendingSlot{index, frame_});')], None),
    ('Release: released on frame 0, whatever the frame (passes)',
     [('pending_.push_back(PendingSlot{index, frame_});', 'pending_.push_back(PendingSlot{index, 0u});')], None),
    # ---- Step 11: EndFrame
    ('EndFrame: the frame counted after the comparison',
     [('    ++frame_;\n    std::vector<PendingSlot> still;\n    for (const auto& p : pending_) {\n        if (frame_ >= p.releasedOnFrame + framesInFlight_) free_.push_back(p.index);\n        else still.push_back(p);\n    }\n    pending_.swap(still);\n',
       '    std::vector<PendingSlot> still;\n    for (const auto& p : pending_) {\n        if (frame_ >= p.releasedOnFrame + framesInFlight_) free_.push_back(p.index);\n        else still.push_back(p);\n    }\n    pending_.swap(still);\n    ++frame_;\n')], None),
    ('EndFrame: > in place of >=',
     [('        if (frame_ >= p.releasedOnFrame + framesInFlight_) free_.push_back(p.index);',
       '        if (frame_ > p.releasedOnFrame + framesInFlight_) free_.push_back(p.index);')], None),
    ('EndFrame: a safe slot lost, not put on the free list',
     [('        if (frame_ >= p.releasedOnFrame + framesInFlight_) free_.push_back(p.index);',
       '        if (frame_ >= p.releasedOnFrame + framesInFlight_) {}')], None),
    ('EndFrame: inUse_ counted down again for a freed slot',
     [('        if (frame_ >= p.releasedOnFrame + framesInFlight_) free_.push_back(p.index);',
       '        if (frame_ >= p.releasedOnFrame + framesInFlight_) { free_.push_back(p.index); --inUse_; }')], None),
    ('EndFrame: erasing while walking skips the next entry (passes)',
     [('    std::vector<PendingSlot> still;\n    for (const auto& p : pending_) {\n        if (frame_ >= p.releasedOnFrame + framesInFlight_) free_.push_back(p.index);\n        else still.push_back(p);\n    }\n    pending_.swap(still);\n',
       '    for (auto it = pending_.begin(); it != pending_.end(); ++it)          // the entry after an erased one is skipped\n'
       '        if (frame_ >= it->releasedOnFrame + framesInFlight_) { free_.push_back(it->index); it = pending_.erase(it); if (it == pending_.end()) break; }\n')], None),
]
for name, pairs, _ in M:
    for a, b in pairs:
        assert SRC['refimpl.cpp'].count(a) == 1, (name, SRC['refimpl.cpp'].count(a), a[:60])
        assert b.count('\n') <= a.count('\n'), (name, 'the replacement has more lines than the search string')
W = Path(tempfile.mkdtemp())
shutil.copytree(C / 'frg', W / 'frg', ignore=shutil.ignore_patterns('build'))
for d in ('lessons', 'apps', 'progress'): (W / d).mkdir()
shutil.copytree(C / 'tools' / 'course', W / 'tools' / 'course')
for f in (W / 'frg' / 'src').rglob('*.cpp'): f.unlink()
for f in (H / 'include').rglob('*.hpp'): shutil.copy(f, W / 'frg' / 'include' / f.relative_to(H / 'include'))
env = {**os.environ, 'FRG_NO_RECORD': '1'}


def run(files, limit=LIMIT):
    fastref.write_sources(files['refimpl.cpp'], W / 'frg' / 'src')   # only the pieces whose text changed are rewritten
    api = W / 'frg' / 'include' / 'Devices' / 'ApiVersion.hpp'
    if api.read_text() != files['ApiVersion.hpp']: api.write_text(files['ApiVersion.hpp'])   # a newer header rebuilds all
    p = subprocess.Popen('./TestEngine.sh 41', cwd=W / 'frg', shell=True, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                         text=True, env=env, start_new_session=True)
    stopped = False
    try:
        out, _ = p.communicate(timeout=limit)
    except subprocess.TimeoutExpired:
        os.killpg(p.pid, signal.SIGINT)                         # Ctrl+C: SIGINT to every process of the run
        stopped = True
        try:
            out, _ = p.communicate(timeout=60)
        except subprocess.TimeoutExpired:
            os.killpg(p.pid, signal.SIGKILL); out, _ = p.communicate()
    lines = out.splitlines()
    passing = next((l.strip() for l in lines if re.match(r'^\s+\d+ of \d+ passing', l)), 'BUILD FAILED' if not stopped else 'no summary')
    if stopped: passing = f'stopped with SIGINT after {limit} s; {passing}'
    return passing, [l.strip() for l in lines if l.startswith('  FAILED') or l.startswith('  CRASHED')], lines


p, f, _ = run(SRC, FIRST_LIMIT)
print(f'{"unchanged":64s} {p.split(".")[0]}  {f}', flush=True)
ONLY = os.environ.get('ONLY', '')
for name, pairs, show in M:
    if ONLY and name not in ONLY.split('|'): continue
    text = SRC['refimpl.cpp']
    for a, b in pairs: text = text.replace(a, pad(a, b))
    p, f, lines = run({**SRC, 'refimpl.cpp': text})
    verdict = 'CAUGHT' if f else 'WAITS' if any('waiting for functions' in l for l in lines) else 'MISSED'
    print(f'{name:64s} {verdict} {p.split(".")[0]}  {f}', flush=True)
    if os.environ.get('SHOWALL'): show = '.'
    if show:
        seen = set()
        for l in lines:
            if re.search(show, l) and not l.startswith('  FAILED') and not l.startswith('  CRASHED') and l.strip() not in seen:
                seen.add(l.strip()); print(f'    | {l.strip()}', flush=True)
shutil.rmtree(W)
