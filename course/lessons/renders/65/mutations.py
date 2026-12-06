# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 65's mutations: each one change to the reference engine's Lesson 65 code; Test65Graph.cpp must catch every one
not marked "(passes)".
    python3 mutations.py COURSE > mutations.out
The tests (TestMain, TestCraft, Test65Graph: 4 + 16 = 20 tests) are compiled once, before the loop, at -O0 as before (the
tests' results do not depend on the optimisation); refimpl.cpp is compiled as lessonkit/fastref.py's pieces, so a
mutation recompiles only the piece it changed, then everything is linked and run, one mutation at a time.
ONLY='name|name' runs only those (with "unchanged"); DRYRUN=1 only counts the search strings
(python3 /home/you/frgtools/mutcheck.py 65 does the same without running anything).
A mutation is CAUGHT when a test fails and the run completes (its passing count plus its FAILED lines make every test);
CRASHED when tests are missing from the count, because the process died (an abort, a crash, a time-out) and took the
tests after it with it; MISSED when nothing failed; BUILD FAILED when it does not compile.
Each name starts with the build step whose rule it breaks (FRG edition, 13 November 2026); twenty-four are the earlier
edition's, renamed. A name ending "(passes)" breaks a rule no test of this lesson can see: the page says "checked only
by reading it", and the run shows that the tests pass. Four of them were the earlier edition's renders/missed.py
(measured MISSED on 11 November), folded in here so that one run and one file hold every verdict: OrderIsValid with >
for >= (a pass is never its own dependency); AssignMemorySlots checking only the last resource of a slot (taken by first
use, a slot's resources end in turn, so the last one ends latest); std::sort for std::stable_sort (libstdc++ sorts 16 or
fewer by insertion, which keeps ties in order, so even the test's tie passes); TopologicalOrder returning the declared
order (always valid: every edge points forward).
The reference's own TopologicalOrder finds its own edges (it does not call DependenciesOf) and returns nothing when its
order fails OrderIsValid: not the function the page's Step 9 writes. So, since 22 November 2026, this file first puts
the answer's TopologicalOrder in its place (ANSWER_TOPO below: the page's "my code" of Step 9, in the reference's short
names: it calls DependenciesOf and checks nothing afterwards), and every run, "unchanged" too, is of that text. The
mutations of Step 8 reach the order tests through DependenciesOf, as they do in the learner's code.
Added the same day: "8 deps: write after write no edge (passes)" (no test gives two writers of one resource to
DependenciesOf or OrderIsValid) and "9 valid: an entry out of range skipped (passes)" (the test's {0, 1, 7} is refused
anyway: lighting, never placed, stays at position 0, not after its dependencies). The second skips the entry and does
not index with it: indexing with 7 is undefined behaviour, and no run of that would measure anything."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path
sys.path.insert(0, 'MAINTAINERS/lessonkit')
import fastref

C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
REF = (H / 'refimpl.cpp').read_text()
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

W = Path(tempfile.mkdtemp())
shutil.copytree(C / 'frg' / 'include', W / 'include')
for f in (H / 'include').rglob('*.hpp'): shutil.copy(f, W / 'include' / f.relative_to(H / 'include'))
V = C / 'frg'
FLAGS = ['-std=c++20', '-O0', '-I', str(W / 'include'), '-I', 'third_party', '-I', 'tests', '-DFRG_HAS_SHADERC=1']
LIBS = ['-lshaderc', '-pthread', '-lvulkan']
env = {**os.environ, 'FRG_NO_RECORD': '1'}
TESTS = []                                            # compiled once: no mutation touches them
for t in ('TestMain', 'TestCraft', 'Test65Graph'):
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
