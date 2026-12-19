"""fastref: compile the reference engine (engine_reference/refimpl.cpp, one 12 000-line file) as many small translation
units, so that a mutation run recompiles only the part a mutation changed.

Why: every mutation run used to recompile all of refimpl.cpp (about 20 s alone, 40 s on a busy machine), and the
course has some 1 800 mutations. Split at top-level `namespace FRG::X { }` blocks into about 24 pieces, a mutation
recompiles one piece.

How the split is made (once per refimpl.cpp content, cached in CACHE/plan-<hash>.json):
  - the preamble (everything before the first block) and every #include outside an #if are put at the top of every
    piece, so each piece sees what the whole file saw at that point and more;
  - candidate cut points are lines where the brace depth returns to 0 outside any #if;
  - pieces of about TARGET lines are tried; a piece that does not compile alone (a file-local helper used across the
    cut, a template defined in an earlier piece) is merged with the piece before it, until every piece compiles.
A mutated text is cut at the same places: the cut lines are mapped from the base text with difflib, line by line.

Use, from a mutation runner:
    import sys; sys.path.insert(0, 'reference/lessonkit'); import fastref
    objs = fastref.objects(text, ['-std=c++20', '-O1', '-I', inc, ...], cwd=...)     # list of .o paths, cached
or, for a runner that copies the course and runs ./TestEngine.sh N there:
    fastref.write_sources(text, W / 'frg' / 'src')    # refimpl_NN.cpp files, rewritten only when their text changed
Check that a split behaves as the whole file: python3 fastref.py check (compiles every piece alone and reports).
"""
import difflib, hashlib, json, os, re, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
from cxxlex import lex
from frgpaths import COURSE_DIR, REF_DIR, SCRATCH_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

H = Path(f'{REF_DIR}/engine_reference')
CACHE = Path(os.environ.get('FASTREF_CACHE', f'{SCRATCH_DIR}/fastref'))
TARGET = 500
NEVER_DEFINED = re.compile(r'used but never defined|declared .static. but never defined')
JOBS = os.cpu_count() or 2


def _sha(s):
    return hashlib.sha1(s.encode()).hexdigest()[:16]


def _cuts(text):
    """Line numbers (0-based, the line after which a cut may go) where brace depth is 0 outside #if."""
    depth = 0; ifs = 0; ok = set()
    line_of = [0] * (len(text) + 1)
    n = 0
    for i, ch in enumerate(text):
        line_of[i] = n
        if ch == '\n': n += 1
    last_line_closed = {}
    for kind, tok, pos in lex(text):
        if kind == 'pp':
            d = tok.strip()[1:].strip()
            if re.match(r'if', d): ifs += 1
            elif d.startswith('endif'): ifs -= 1
        elif kind == 'op':
            if tok == '{': depth += 1
            elif tok == '}':
                depth -= 1
                if depth == 0 and ifs == 0: last_line_closed[line_of[pos]] = True
    return sorted(last_line_closed)


def _preamble_end(lines):
    for i, l in enumerate(lines):
        if l.startswith('namespace FRG') and '{}' not in l: return i
    raise SystemExit('fastref: no first block found')


def _hoisted(lines, start):
    out = []; ifs = 0
    for l in lines[start:]:
        s = l.strip()
        if s.startswith('#if'): ifs += 1
        elif s.startswith('#endif'): ifs -= 1
        elif s.startswith('#include') and ifs == 0 and s not in out: out.append(s)
    return out


def _definition(text, name, outside=None):
    """The text of the one definition of the file-local function NAME (a line that starts a definition, through its
    closing brace), or None. A static function declared above its use and defined in a later piece is copied into the
    piece that uses it: a static function has internal linkage, so each piece may have its own copy."""
    lines = text.splitlines(keepends=True)
    pat = re.compile(r'^(static\s+)?[\w:<>,\s\*&]*\b' + re.escape(name) + r'\s*\(')
    for i, l in enumerate(lines):
        if not pat.match(l): continue
        j = i; depth = 0; seen = False; body = []
        while j < len(lines):
            body.append(lines[j])
            for kind, tok, _ in lex(lines[j]):
                if kind == 'op' and tok == '{': depth += 1; seen = True
                elif kind == 'op' and tok == '}': depth -= 1
                elif kind == 'op' and tok == ';' and not seen: body = None; break
            if body is None or (seen and depth == 0): break
            j += 1
        if body: return _wrap_in_namespaces(text, sum(len(x) for x in lines[:i]), ''.join(body))
    return None


def _wrap_in_namespaces(text, pos, body):
    """BODY, wrapped in the namespaces that enclose position POS of TEXT (named or anonymous), so that the copy
    defines the same function the piece declared."""
    stack = []; pending = None
    for kind, tok, at in lex(text[:pos]):
        if kind in ('ws', 'lc', 'bc', 'pp'): continue
        if kind == 'id' and tok == 'namespace': pending = ''; continue
        if pending is not None:
            if tok == '{': stack.append(pending); pending = None; continue
            if kind == 'id' or tok == '::': pending += tok; continue
            pending = None                               # namespace alias or using: not a block
        if tok == '{': stack.append(None)
        elif tok == '}' and stack: stack.pop()
    names = [s for s in stack if s is not None]
    return ''.join(f'namespace {s} {{\n' for s in names) + body + '}\n' * len(names)


def _never_defined(stderr):
    return sorted(set(re.findall(r"warning: .(?:[^']*?\s)?(?:[\w:]*::)?(\w+)\([^']*. used but never defined", stderr)))


def _piece_text(pre, lines, a, b):
    return pre + f'#line {a + 1} "refimpl.cpp"\n' + ''.join(lines[a:b])


def _compiles(src, flags, tag):
    d = CACHE / 'check'; d.mkdir(parents=True, exist_ok=True)
    f = d / f'{tag}.cpp'; f.write_text(src)
    # -c, not -fsyntax-only: g++ says a static function is "used but never defined" only when it generates code.
    r = subprocess.run(['g++', *flags, '-c', '-O0', str(f), '-o', os.devnull], capture_output=True, text=True)
    return r.returncode == 0 and not NEVER_DEFINED.search(r.stderr), r.stderr


def _flags_for_check():
    # The course's headers with the reference's own over them, copied afresh for each plan: a header changed since the
    # last copy made every piece fail to compile, and the plan collapse into one piece (found 13 November).
    import shutil
    inc = CACHE / 'include'
    shutil.rmtree(inc, ignore_errors=True)
    shutil.copytree(f'{COURSE_DIR}/frg/include', inc)
    for f in (H / 'include').rglob('*.hpp'):
        (inc / f.relative_to(H / 'include')).parent.mkdir(parents=True, exist_ok=True)
        shutil.copy(f, inc / f.relative_to(H / 'include'))
    return ['-std=c++20', '-I', str(inc), '-I', f'{COURSE_DIR}/frg/third_party', '-DFRG_HAS_SHADERC=1']


_BASE = None


def _base():
    """refimpl.cpp as it was when this process first asked: a run's mutations are made from the text it read at its
    start, so a change to refimpl.cpp during a run must not move its cuts."""
    global _BASE
    if _BASE is None: _BASE = (H / 'refimpl.cpp').read_text()
    return _BASE


def plan(base=None):
    """The cut lines and the preamble for the base text (refimpl.cpp as it is now), made once and cached. One process
    makes a plan at a time (a lock); the last plan's cuts are tried first on a changed file, mapped line by line."""
    import fcntl
    base = base if base is not None else _base()
    CACHE.mkdir(parents=True, exist_ok=True)
    pf = CACHE / f'plan-{_sha(base)}.json'
    if pf.exists(): return json.loads(pf.read_text())
    with open(CACHE / 'plan.lock', 'w') as lock:
        fcntl.flock(lock, fcntl.LOCK_EX)
        if pf.exists(): return json.loads(pf.read_text())
        p = _make_plan(base)
        pf.write_text(json.dumps(p))
        (CACHE / 'last-base.txt').write_text(base); (CACHE / 'last-plan.json').write_text(json.dumps(p))
        return p


def _make_plan(base):
    lines = base.splitlines(keepends=True)
    start = _preamble_end(lines)
    pre = ''.join(lines[:start]) + '\n'.join(_hoisted(lines, start)) + '\n'
    flags = _flags_for_check()
    # The last plan's cuts, carried over to this text, when every piece still compiles alone.
    lb, lp = CACHE / 'last-base.txt', CACHE / 'last-plan.json'
    if lb.exists() and lp.exists():
        old_lines = lb.read_text().splitlines(keepends=True); old = json.loads(lp.read_text())
        m = difflib.SequenceMatcher(None, old_lines, lines, autojunk=False)
        mp = {}
        for tag, i1, i2, j1, j2 in m.get_opcodes():
            if tag == 'equal':
                for k in range(i2 - i1 + 1): mp[i1 + k] = j1 + k
        if all(b in mp for b in old['bounds'][:-1]) and mp.get(old['bounds'][0]) == start:
            bounds = [mp[b] for b in old['bounds'][:-1]] + [len(lines)]
            names = old.get('extras') or [[]] * (len(bounds) - 1)
            texts = [_piece_text(pre, lines, a, b) + ''.join(_definition(base, n) or '' for n in ns)
                     for (a, b), ns in zip(zip(bounds[:-1], bounds[1:]), names)]
            with ThreadPoolExecutor(JOBS) as ex:
                res = list(ex.map(lambda it: _compiles(it[1], flags, f'r{it[0]}'), enumerate(texts)))
            if all(ok for ok, _ in res):
                print('fastref: the last plan\'s cuts still hold', file=sys.stderr)
                return {'pre': pre, 'bounds': bounds, 'extras': names, 'base_sha': _sha(base)}
    cand = [c + 1 for c in _cuts(base) if c + 1 > start]
    # pieces of about TARGET lines
    bounds = [start]
    for c in cand:
        if c - bounds[-1] >= TARGET and len(lines) - c >= TARGET // 2: bounds.append(c)
    bounds.append(len(lines))
    extras = {}                                         # piece's first line -> names of statics copied into it
    def text_of(ab):
        return _piece_text(pre, lines, *ab) + ''.join(_definition(base, n) for n in extras.get(str(ab[0]), []))
    while True:
        pieces = list(zip(bounds[:-1], bounds[1:]))
        with ThreadPoolExecutor(JOBS) as ex:
            res = list(ex.map(lambda ab: _compiles(text_of(ab), flags, f'p{ab[0]}'), pieces))
        bad = [i for i, (ok, _) in enumerate(res) if not ok]
        if not bad: break
        i = bad[0]
        missing = _never_defined(res[i][1])
        if missing and 'error:' not in res[i][1] and all(_definition(base, n) for n in missing):
            print(f'fastref: piece at line {pieces[i][0] + 1} gets its own copy of {", ".join(missing)}', file=sys.stderr)
            extras.setdefault(str(pieces[i][0]), []).extend(n for n in missing if n not in extras.get(str(pieces[i][0]), []))
            continue
        if i == 0: raise SystemExit('fastref: the first piece does not compile alone:\n' + res[0][1][:3000])
        print(f'fastref: piece at line {pieces[i][0] + 1} needs the one before it: '
              + (re.findall(r'error: .*|warning: .*never defined.*', res[i][1]) or ['?'])[0][:150], file=sys.stderr)
        extras.pop(str(pieces[i][0]), None)
        del bounds[i]                                   # merge piece i into piece i - 1
    return {'pre': pre, 'bounds': bounds, 'extras': [extras.get(str(b), []) for b in bounds[:-1]], 'base_sha': _sha(base)}


def pieces(text, base=None):
    """The text cut where the base text is cut: a list of piece sources, each compilable alone."""
    base = base if base is not None else _base()
    p = plan(base)
    bl = base.splitlines(keepends=True); tl = text.splitlines(keepends=True)
    if text == base:
        mapped = p['bounds']
    else:
        m = difflib.SequenceMatcher(None, bl, tl, autojunk=False)
        mp = {}
        for tag, i1, i2, j1, j2 in m.get_opcodes():
            if tag == 'equal':
                for k in range(i2 - i1 + 1): mp[i1 + k] = j1 + k
        mapped = []
        for b in p['bounds']:
            if b not in mp: raise SystemExit(f'fastref: the mutation changes the cut at line {b + 1}; cut list must be kept')
            mapped.append(mp[b])
        if p['bounds'][-1] == len(bl): mapped[-1] = len(tl)
    return [_piece_text(p['pre'], tl, a, b) + ''.join(_definition(text, n) for n in names)
            for (a, b), names in zip(zip(mapped[:-1], mapped[1:]), p.get('extras') or [[]] * (len(mapped) - 1))]


def write_sources(text, src_dir, base=None):
    """Writes refimpl_NN.cpp files into src_dir, touching only those whose text changed (TestEngine.sh rebuilds by
    date). Removes a refimpl.cpp there."""
    src_dir = Path(src_dir)
    (src_dir / 'refimpl.cpp').unlink(missing_ok=True)
    ps = pieces(text, base)
    # The preamble (every header) is the same in each piece: it goes in refimpl_pre.hpp, which each piece includes, and
    # is precompiled (refimpl_pre.hpp.gch, with TestEngine's own flags, from frg/build/obj/flags once a first run has
    # written them): a piece then compiles in about a third of the time. g++ ignores a .gch made with other flags and
    # reads the header instead, so the result never depends on it.
    pre = plan(base if base is not None else _base())['pre']
    head = src_dir / 'refimpl_pre.hpp'
    if not head.exists() or head.read_text() != pre: head.write_text(pre)
    flags_file = src_dir.parent / 'build' / 'obj' / 'flags'
    gch = src_dir / 'refimpl_pre.hpp.gch'; stamp = src_dir / 'refimpl_pre.flags'
    if flags_file.exists():
        want = flags_file.read_text().strip() + '|' + _sha(pre)
        # Stale when the flags or the preamble changed, or any header it reads did (a mutation of Flags.hpp, say):
        # g++ would use the old precompiled header and then read the changed one again ("redefinition of class
        # Flags", found 13 November by Lesson 06's runner). The headers it reads are in its depfile.
        dep = src_dir / 'refimpl_pre.d'
        def stale():
            if not gch.exists() or not stamp.exists() or stamp.read_text() != want or not dep.exists(): return True
            g = gch.stat().st_mtime
            if head.stat().st_mtime > g: return True
            for d in dep.read_text().replace('\\\n', ' ').split()[1:]:
                f = d if os.path.isabs(d) else str(src_dir.parent / d)
                if not os.path.exists(f) or os.path.getmtime(f) > g: return True
            return False
        if stale():
            cmd = flags_file.read_text().split() + ['-x', 'c++-header', str(head), '-o', str(gch), '-MMD', '-MF', str(dep)]
            if subprocess.run(cmd, cwd=src_dir.parent, capture_output=True).returncode == 0: stamp.write_text(want)
            else: gch.unlink(missing_ok=True); dep.unlink(missing_ok=True)
    for i, s in enumerate(ps):
        assert s.startswith(pre)
        s = '#include "refimpl_pre.hpp"\n' + s[len(pre):]
        f = src_dir / f'refimpl_{i:02d}.cpp'
        if not f.exists() or f.read_text() != s: f.write_text(s)
    for f in src_dir.glob('refimpl_*.cpp'):
        if int(f.stem.split('_')[1]) >= len(ps): f.unlink()
    return len(ps)


def objects(text, flags, cwd=None, base=None):
    """Compiles the pieces with these flags (as g++ is run from cwd) and returns their .o paths; an object is reused
    when its piece's text and the flags are the same as before. Raises CalledProcessError with the compiler's output
    when a piece fails."""
    ps = pieces(text, base)
    key = _sha(' '.join(flags) + '|' + str(cwd))
    d = CACHE / 'obj' / key; d.mkdir(parents=True, exist_ok=True)
    def one(s):
        h = _sha(s); o = d / f'{h}.o'
        if o.exists(): return str(o)
        f = d / f'{h}.cpp'; f.write_text(s)
        r = subprocess.run(['g++', *flags, '-c', str(f), '-o', str(o) + '.tmp'], cwd=cwd, capture_output=True, text=True)
        if r.returncode != 0:
            raise subprocess.CalledProcessError(r.returncode, 'g++', r.stdout, r.stderr)
        os.replace(str(o) + '.tmp', o)
        return str(o)
    with ThreadPoolExecutor(JOBS) as ex:
        return list(ex.map(one, ps))


if __name__ == '__main__' and sys.argv[1:2] == ['check']:
    p = plan()
    b = p['bounds']
    print(f'{len(b) - 1} pieces; lines per piece: {[y - x for x, y in zip(b[:-1], b[1:])]}')
