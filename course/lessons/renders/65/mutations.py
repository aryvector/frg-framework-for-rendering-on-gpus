# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 65's mutations: each one change to the reference engine's Lesson 65 code (refimpl.cpp), a mistake against one
rule of Steps 8 to 12; each name starts with the number of the step whose rule it breaks. Test65Graph.cpp must catch
every one, except those marked (passes): the ones the page says no test can see ("checked only by reading"), or that
give the same answers as the right code here.
    python mutations.py <your course folder> > mutations.out      (Git Bash or cmd; TestEngine.bat finds cl)
Needs the reference engine (MAINTAINERS/engine_reference: not in your copy); mutations.out is its run.
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), as TestEngine.bat builds: cl, /W3. None of the
16 tests needs a GPU.
The reference's own TopologicalOrder finds its own edges (it does not call DependenciesOf): not the function the
page's Step 9 writes. So this file first puts the answer's TopologicalOrder in its place (ANSWER_TOPO below: the
page's "my code" of Step 9, in the reference's short names), and every run, "unchanged" too, is of that text. The
mutations of Step 8 reach the order tests through DependenciesOf, as they do in the learner's code.
"9 valid: an entry out of range skipped (passes)" skips the entry and does not index with it: indexing with 7 is
undefined behaviour, and no run of that would measure anything.
Each mutation edits refimpl.cpp, puts it in a copy of the course's frg/ as its only source (src/Reference.cpp), and
runs TestEngine.bat 65 there, as the learner runs it from a Windows prompt (Git's Unix tools off PATH). The reference's
headers are copied over the course's once, before the first run. TestEngine.bat builds every file again on each run. A
run still going after LIMIT seconds is ended with taskkill /T /F, and what it printed up to then is reported.
ONLY='name|name' runs only those (a name that matches none runs only "unchanged"). PART=k/n runs every n-th mutation
from the k-th (part 1 also runs "unchanged"). DRYRUN=1 checks every search string and stops before any compile.
KEEP=DIR writes what each run printed to DIR/<name>.txt.
Each search string must occur exactly once in refimpl.cpp.
Verdicts: CAUGHT (a test fails or crashes, or the whole run crashes), MISSED (every test passes), WAITS (a function is
still to write), NOT BUILT (the mutation itself is wrong), NO COUNT (no summary line: nothing to count).
Moved to Windows on 8 December 2026, the list of mutations unchanged."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path

C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
REF = (H / 'refimpl.cpp').read_text(encoding='utf-8')
LIMIT = 900   # seconds: a run builds every file again first
TOPO = 'std::vector<uint32_t> TopologicalOrder(const std::vector<PassDescription>& p) {\n'
ANSWER_TOPO = TOPO + '''    const uint32_t n = static_cast<uint32_t>(p.size());
    std::vector<std::vector<uint32_t>> after(n);
    std::vector<uint32_t> waitingFor(n, 0u);
    for (uint32_t i = 0; i < n; ++i)
        for (uint32_t d : DependenciesOf(p, i)) { after[d].push_back(i); ++waitingFor[i]; }
    std::vector<uint32_t> ready, out;
    for (uint32_t i = 0; i < n; ++i) if (waitingFor[i] == 0u) ready.push_back(i);
    while (!ready.empty()) {
        const uint32_t v = ready.back(); ready.pop_back(); out.push_back(v);
        for (uint32_t w : after[v]) if (--waitingFor[w] == 0u) ready.push_back(w);
    }
    return out;
}
'''
_a = REF.index(TOPO); _b = REF.index('bool OrderIsValid(const std::vector<PassDescription>& p, const std::vector<uint32_t>& order) {')
assert REF.count(TOPO) == 1 and _a < _b
REF = REF[:_a] + ANSWER_TOPO + REF[_b:]              # the answer's TopologicalOrder for the reference's (see above)
DEPS_EDGE = '&& (Writes(mine.access) || Writes(theirs.access))) edge = true;'
DEPS_LOOP = '    for (uint32_t i = 0; i < pass; ++i) {\n        bool edge = false;\n        for (const auto& mine'
FITS = 'for (uint32_t other : slots[s]) fits = fits && CanAlias(*lifetimes[r], *lifetimes[other]);'
NEED = '        if (!need) continue;\n        needed[i] = true;'
M = [
    # Step 8: DependenciesOf
    ('8 deps: read after read an edge', DEPS_EDGE, ') edge = true;'),
    ('8 deps: only my write counts', DEPS_EDGE, '&& Writes(mine.access)) edge = true;'),
    ('8 deps: only their write counts', DEPS_EDGE, '&& Writes(theirs.access)) edge = true;'),
    ('8 deps: later passes too', DEPS_LOOP,
     '    for (uint32_t i = 0; i < p.size(); ++i) {\n        if (i == pass) continue;\n        bool edge = false;\n        for (const auto& mine'),
    ('8 deps: a pass once for each shared resource', DEPS_EDGE, '&& (Writes(mine.access) || Writes(theirs.access))) out.push_back(i);'),
    ('8 deps: descending', DEPS_LOOP, '    for (uint32_t i = pass; i-- > 0;) {\n        bool edge = false;\n        for (const auto& mine'),
    ('8 deps: ReadWrite not a write (passes)', DEPS_EDGE,
     '&& (mine.access == Access::Write || theirs.access == Access::Write)) edge = true;'),
    ('8 deps: write after write no edge (passes)', DEPS_EDGE, '&& (Writes(mine.access) != Writes(theirs.access))) edge = true;'),
    # Step 9: TopologicalOrder and OrderIsValid
    ('9 order: every pass ready at once', 'for (uint32_t i = 0; i < n; ++i) if (waitingFor[i] == 0u) ready.push_back(i);',
     'for (uint32_t i = 0; i < n; ++i) ready.push_back(i);'),
    ('9 order: edges reversed', '{ after[d].push_back(i); ++waitingFor[i]; }', '{ after[i].push_back(d); ++waitingFor[d]; }'),
    ('9 order: the order as declared (passes)', TOPO,
     TOPO + '    { std::vector<uint32_t> declared(p.size()); for (uint32_t i = 0; i < p.size(); ++i) declared[i] = i; return declared; }\n'),
    ('9 valid: size not checked', '    if (order.size() != p.size()) return false;                 // every pass, once\n', ''),
    ('9 valid: repeats allowed', 'if (order[i] >= p.size() || seen[order[i]]) return false;', 'if (order[i] >= p.size()) return false;'),
    ('9 valid: an entry out of range skipped (passes)', 'if (order[i] >= p.size() || seen[order[i]]) return false;',
     'if (order[i] >= p.size()) continue;\n        if (seen[order[i]]) return false;'),
    ('9 valid: dependencies not checked', '            if (pos[d] >= pos[i]) return false;\n    return true;', '            if (false) return false;\n    return true;'),
    ('9 valid: > for >= (passes)', 'if (pos[d] >= pos[i]) return false;', 'if (pos[d] > pos[i]) return false;'),
    ('9 valid: a right order refused', '            if (pos[d] >= pos[i]) return false;\n    return true;',
     '            if (pos[d] >= pos[i]) return false;\n    return false;'),
    # Step 10: PassesNeeded
    ('10 needed: every pass', NEED, '        needed[i] = true;'),
    ('10 needed: first pass forward', '    for (size_t i = p.size(); i-- > 0;) {\n        bool need = false;',
     '    for (size_t i = 0; i < p.size(); ++i) {\n        bool need = false;'),
    ('10 needed: ReadWrite does not make it needed', 'for (const auto& u : p[i].uses) if (Writes(u.access) && isLive(u.resource)) need = true;',
     'for (const auto& u : p[i].uses) if (u.access == Access::Write && isLive(u.resource)) need = true;'),
    ('10 needed: a write does not end the need', '            if (u.access == Access::Write) live.erase(std::remove(live.begin(), live.end(), u.resource), live.end());\n', ''),
    ('10 needed: reads not added', '            if (u.access != Access::Write && !isLive(u.resource)) live.push_back(u.resource);', '            if (false) live.push_back(u.resource);'),
    ('10 needed: ReadWrite does not keep', '            if (u.access != Access::Write && !isLive(u.resource)) live.push_back(u.resource);',
     '            if (u.access == Access::Read && !isLive(u.resource)) live.push_back(u.resource);'),
    ('10 needed: in first, then out', '''        for (const auto& u : p[i].uses)
            if (u.access == Access::Write) live.erase(std::remove(live.begin(), live.end(), u.resource), live.end());
        for (const auto& u : p[i].uses)
            if (u.access != Access::Write && !isLive(u.resource)) live.push_back(u.resource);''',
     '''        for (const auto& u : p[i].uses)
            if (u.access != Access::Write && !isLive(u.resource)) live.push_back(u.resource);
        for (const auto& u : p[i].uses)
            if (u.access == Access::Write) live.erase(std::remove(live.begin(), live.end(), u.resource), live.end());'''),
    ('10 needed: a pass not needed changes the set', NEED, '        needed[i] = need;'),
    # Step 11: ResourceLifetimes
    ('11 lifetimes: pass index, not position', 'if (!out[u.resource]) out[u.resource] = Lifetime{i, i};\n            else out[u.resource]->last = i;',
     'if (!out[u.resource]) out[u.resource] = Lifetime{order[i], order[i]};\n            else out[u.resource]->last = order[i];'),
    ('11 lifetimes: last never moves', '            else out[u.resource]->last = i;\n', ''),
    ('11 lifetimes: first moves too', '            else out[u.resource]->last = i;\n', '            else out[u.resource] = Lifetime{i, i};\n'),
    ('11 lifetimes: every id gets one', '            else out[u.resource]->last = i;\n        }\n    return out;',
     '            else out[u.resource]->last = i;\n        }\n    for (auto& l : out) if (!l) l = Lifetime{0u, 0u};\n    return out;'),
    ('11 lifetimes: largest over the order only', 'for (const auto& pass : p) for (const auto& u : pass.uses) maxId = std::max(maxId, u.resource);',
     'for (uint32_t o : order) for (const auto& u : p[o].uses) maxId = std::max(maxId, u.resource);'),
    ('11 lifetimes: no entry when no pass uses one (passes)', 'std::vector<std::optional<Lifetime>> out(maxId + 1u);',
     'std::vector<std::optional<Lifetime>> out(maxId == 0u ? 0u : maxId + 1u);'),
    # Step 12: AssignMemorySlots
    ('12 slots: by id, not first use', '    std::stable_sort(ids.begin(), ids.end(), [&](uint32_t a, uint32_t b) { return lifetimes[a]->first < lifetimes[b]->first; });\n', ''),
    ('12 slots: ties by descending id', 'return lifetimes[a]->first < lifetimes[b]->first; });\n    std::vector<std::optional<uint32_t>> slot(',
     'return lifetimes[a]->first < lifetimes[b]->first || (lifetimes[a]->first == lifetimes[b]->first && a > b); });\n    std::vector<std::optional<uint32_t>> slot('),
    ('12 slots: std::sort for std::stable_sort (passes)', 'std::stable_sort(ids.begin(), ids.end(),', 'std::sort(ids.begin(), ids.end(),'),
    ('12 slots: touching may share', FITS,
     'for (uint32_t other : slots[s]) fits = fits && (lifetimes[r]->last <= lifetimes[other]->first || lifetimes[other]->last <= lifetimes[r]->first);'),
    ('12 slots: only the first resource checked', FITS, 'fits = CanAlias(*lifetimes[r], *lifetimes[slots[s][0]]);'),
    ('12 slots: only the last resource checked (passes)', FITS, 'fits = CanAlias(*lifetimes[r], *lifetimes[slots[s].back()]);'),
    ('12 slots: a new slot each', '            if (fits) break;\n        }\n        if (s == slots.size()) slots.emplace_back();',
     '        }\n        if (s == slots.size()) slots.emplace_back();'),
    ('12 slots: no fit goes to slot 0', '        if (s == slots.size()) slots.emplace_back();',
     '        if (s == slots.size()) { if (slots.empty()) slots.emplace_back(); s = 0u; }'),
    ('12 slots: no life gets slot 0', 'std::vector<std::optional<uint32_t>> slot(lifetimes.size());',
     'std::vector<std::optional<uint32_t>> slot(lifetimes.size(), 0u);'),
]
for name, a, b in M: assert REF.count(a) == 1, (name, a[:60], REF.count(a))
if os.environ.get('DRYRUN'):
    print(f'{len(M)} mutations of refimpl.cpp: every search string found exactly once'); sys.exit(0)

W = Path(tempfile.mkdtemp(prefix='mut65-'))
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
    p = subprocess.Popen(['cmd', '/c', str(W / 'frg' / 'TestEngine.bat'), '65'], cwd=W / 'frg', stdout=subprocess.PIPE,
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
    if KEEP:
        (KEEP / (re.sub(r'[^A-Za-z0-9]+', '_', name).strip('_') + '.txt')).write_text(
            ''.join(l.replace(str(W), '<copy>') + '\n' for l in lines), encoding='utf-8')
    print(f'{name:52s} {v} {p}  {f}', flush=True)
    if p.startswith('the run crashed') or any(x.startswith('CRASHED') for x in f):
        for l in lines:
            if CRASH.search(l) and not l.startswith('  FAILED') and not l.startswith('  CRASHED'):
                print(f'    | {l.strip()}', flush=True)
shutil.rmtree(W, ignore_errors=True)
