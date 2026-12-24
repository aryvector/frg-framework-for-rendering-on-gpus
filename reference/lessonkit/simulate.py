#!/usr/bin/env python3
"""What a learner sees after each step of an engine lesson, from real TestEngine runs (UPDATE-PLAN.md section 4).

    python3 simulate.py every  COURSE                      the function table: every engine function, its lesson and file
    python3 simulate.py run    COURSE LESSON ANSWER OUT    one TestEngine run per step, into OUT/step-K.txt

The learner at lesson N has lessons 1 to N-1 finished and lesson N in progress. So the engine is the reference
(engine_reference/refimpl.cpp) without any function of lesson N or later, plus the lesson's answer up to step K.

ANSWER is a folder laid out like frg/ (include/<Module>/X.hpp, src/<Module>/X.cpp). Code in it is split into steps by marker lines:
    //@@ step 5          the lines that follow are written in step 5
    //@@ end             back to lines that are always there (includes, namespace)
Marker lines never reach the build. A header in ANSWER replaces the shipped one; a source is added to frg/src.

Outputs: OUT/step-0.txt (nothing written yet), OUT/step-K.txt for each step K that has code, OUT/final.txt (every
step), OUT/upto.txt ("TestEngine.sh N upto" with every step: the earlier lessons still pass), OUT/chunks.json (each
step's code, per file, exactly as compiled), OUT/summary.json (per step: passing, total, the tests that passed).
"""
import hashlib, json, os, re, shutil, subprocess, sys, tempfile, time
from pathlib import Path

KIT = Path(__file__).resolve().parent
BUNDLE = KIT.parent
REF = BUNDLE / 'engine_reference'
CACHE = KIT / ('cache' if os.name == 'nt' else 'cache.linux')   # MSVC's names and g++'s differ
# Windows (from 3 December 2026): TestEngine.bat built by MSVC on lavapipe; msvcobj reads the objects (lessonkit/msvcobj.py).
WIN = os.name == 'nt'
if WIN:
    from wintools import bat_env
    import msvcobj

def test_engine(v, *args):
    """FRG_NO_RECORD=1 TestEngine with these arguments, in the frg folder v, as the learner runs it."""
    if WIN:
        v = Path(v).resolve()
        return subprocess.run(['cmd', '/c', str(v / 'TestEngine.bat'), *args], cwd=v, capture_output=True, text=True,
                              env=bat_env({'FRG_NO_RECORD': '1'}))
    return sh('FRG_NO_RECORD=1 ./TestEngine.sh' + ''.join(' ' + a for a in args), v)

def write_whole(path, text):
    """path written whole or not at all: concurrent checkstage and resim runs share KIT/cache, and one must never read
    another's half-written or missing file (AUDIT-TOOLS 4, 6 December)."""
    tmp = path.with_name(f'{path.name}.{os.getpid()}.tmp')
    try:
        tmp.write_text(text)
        for i in range(50):         # Windows refuses the replace while another run has path open to read it
            try: os.replace(tmp, path); return
            except PermissionError:
                if i == 49: raise
                time.sleep(0.2)
    finally:
        tmp.unlink(missing_ok=True)     # KIT/cache is tracked (reference/): no .tmp may stay (TR2 S1)

def read_whole(path):
    """path's text, retried as write_whole retries: a reader can get PermissionError while a replace is in progress."""
    for i in range(50):
        try: return path.read_text()
        except PermissionError:
            if i == 49: raise
            time.sleep(0.2)

def sha1(text):
    return hashlib.sha1(text.encode()).hexdigest()

def src_hash(frg):
    """sha1 of frg/tests and frg/include (paths and bytes), the inputs of the function table; build/ left out, as
    workdir() leaves it out."""
    h = hashlib.sha1()
    for rel, f in sorted((f.relative_to(frg).as_posix(), f) for d in ('tests', 'include') for f in (Path(frg) / d).rglob('*')):
        if f.is_file() and 'build' not in rel.split('/'):
            data = f.read_bytes(); h.update(f'{rel}\0{len(data)}\0'.encode()); h.update(data)
    return h.hexdigest()

def every_stale(course):
    """True when the function table is missing, or was not built from the course's frg/tests and frg/include as they
    are now: every.tsv.sha1 holds the hash of the inputs every() copied and the table's own hash. A touch-only change
    is not stale; an edit made while every() ran is (TR2 E3)."""
    t, s = CACHE / 'every.tsv', CACHE / 'every.tsv.sha1'
    if not (t.exists() and s.exists()): return True
    return read_whole(s).split() != [src_hash(Path(course) / 'frg'), sha1(read_whole(t))]

def sh(cmd, cwd, env=None, check=False):
    r = subprocess.run(cmd, cwd=cwd, shell=True, capture_output=True, text=True, env={**os.environ, **(env or {})})
    if check and r.returncode: raise SystemExit(f'{cmd}: {r.stderr[-2000:]}')
    return r

def workdir(course):
    w = Path(tempfile.mkdtemp(prefix='frgsim-'))
    shutil.copytree(Path(course) / 'frg', w / 'frg', ignore=shutil.ignore_patterns('build'))
    for d in ('lessons', 'apps'):
        (w / d).mkdir()
    shutil.copytree(Path(course) / 'tools' / 'course', w / 'tools' / 'course')
    for f in (Path(course) / 'lessons').glob('*.html'): (w / 'lessons' / f.name).touch()
    (w / 'progress').mkdir()
    for f in (w / 'frg' / 'src').rglob('*.cpp'): f.unlink()
    return w

def every(course):
    """lesson, file, shown name for every function the tests need, as MissingReport attributes them."""
    w = workdir(course)
    v = w / 'frg'
    src = src_hash(v)               # what this rebuild copied, before it runs: a later edit leaves the table stale
    r = test_engine(v)
    log = v / 'build' / 'build.log'
    if not any(w in log.read_text(errors='replace') for w in ('undefined reference', 'unresolved external')):
        raise SystemExit('expected undefined references with an empty src')
    if WIN:
        r = subprocess.run([str(v.resolve() / 'build' / 'MissingReport.exe'), r'build\build.log', 'include', '0', 'TestEngine.bat',
                            '--every-lesson'], cwd=v.resolve(), capture_output=True, text=True)
        if r.returncode: raise SystemExit(f'MissingReport: {r.stderr[-2000:]}')
    else:
        r = sh('build/MissingReport build/build.log include 0 ./TestEngine.sh --every-lesson', v, check=True)
    rows = [l.split('\t') for l in r.stdout.splitlines() if l.count('\t') == 2]
    CACHE.mkdir(exist_ok=True)
    write_whole(CACHE / 'every.tsv', r.stdout)
    write_whole(CACHE / 'every.tsv.sha1', f'{src} {sha1(r.stdout)}\n')   # after the table: a reader between sees stale
    shutil.rmtree(w)
    return rows

def qualified(shown):
    """'Buffer::Write(void const*, unsigned long) const' -> 'Buffer::Write'; 'operator<<(LogMessage&, Error const&)' -> 'operator<<'."""
    s = re.sub(r'\[abi:[^\]]*\]', '', shown)
    m = re.match(r'(.*?operator\s*(?:\(\)|[^(]+))\(', s)
    if m: return m.group(1).strip()
    depth = 0
    for i, ch in enumerate(s):
        if ch == '<': depth += 1
        elif ch == '>': depth -= 1
        elif ch == '(' and depth == 0: return re.sub(r'<.*>', '', s[:i]).strip()
    return s

def param_count(shown):
    """How many parameters a demangled signature has: top-level commas, so std::map<A, B> is one."""
    inner = shown[shown.index('(') + 1:shown.rindex(')')] if '(' in shown else ''
    depth, n = 0, (1 if inner.strip() and inner.strip() != 'void' else 0)
    for ch in inner:
        depth += ch in '<('
        depth -= ch in '>)'
        n += ch == ',' and depth == 0
    return n


def param_words(shown):
    """The words of a signature's parameter list, as the source spells them (VkFoo_T is VkFoo)."""
    inner = shown[shown.index('(') + 1:shown.rindex(')')] if '(' in shown else ''
    return [re.sub(r'_T$', '', w) for w in re.findall(r'[A-Za-z_]\w*', inner)]


def split_key(shown, overloads):
    """name|word|count for remove_defs: a word of this overload's parameters that no other overload of the name has
    (InheritedRenderPass, for Lesson 67's BeginSecondary beside Lesson 61's, whose first parameters are the same); the
    first parameter's word when every word is shared."""
    # Only words the source spells as the demangler does: not the built-in types (the demangler's "unsigned int" is
    # the source's uint32_t), nor std or const (found 13 November, DescriptorAllocator::Allocate|unsigned not found).
    builtin = {'unsigned', 'signed', 'int', 'long', 'short', 'char', 'float', 'double', 'bool', 'void', 'const',
               'volatile', 'std', 'cxx11', '__cxx11'}
    mine = [w for w in param_words(shown) if w not in builtin]
    others = {w for o in overloads if o != shown for w in param_words(o)}
    word = next((w for w in mine if w not in others), None) or first_param_word(shown)
    return qualified(shown) + '|' + word + '|' + str(param_count(shown)) if word else None

def first_param_word(shown):
    """The last word of the first parameter's type: 'NameOf(FRG::Core::ErrorCode)' -> 'ErrorCode'. Tells overloads apart."""
    inner = shown[shown.index('(') + 1:shown.rindex(')')] if '(' in shown else ''
    first = inner.split(',')[0]
    # A template parameter is told apart by its template's name: std::span<unsigned int const> is "span", which the
    # source also spells span, where its element type is spelled uint32_t there (found 4 November, Lesson 22).
    t = re.match(r'\s*(?:const\s+)?(?:[\w:]+::)?(\w+)\s*<', first)
    if t: return t.group(1)
    first = re.sub(r'\b(Vk\w+)_T\b', r'\1', first)               # VkShaderModule_T* is spelled VkShaderModule
    words = re.findall(r'[A-Za-z_]\w*', first)
    words = [w for w in words if w not in ('const', 'unsigned', 'std', 'FRG')]
    return words[-1] if words else ''

def split_answer(path):
    """{step: text} plus the always-there text, for one answer file."""
    always, steps, cur, before = [], {}, None, None
    for line in path.read_text().splitlines(keepends=True):
        m = re.match(r'\s*//@@ step (\d+)\s*$', line)
        if m: cur = int(m.group(1)); steps.setdefault(cur, []); continue
        b = re.match(r'\s*//@@ before (\d+)\s*$', line)
        if b: before = int(b.group(1)); continue
        if re.match(r'\s*//@@ end\s*$', line): cur = None; before = None; continue
        if before is not None: continue          # an earlier lesson's version, in place until step `before`: not shown
        (steps[cur] if cur is not None else always).append(line)
    return always, steps

def assemble(path, upto):
    """The file as it is after step `upto`: always-there lines, and step lines in place for steps <= upto.

    `//@@ before K` ... `//@@ end` holds what the learner's file has until step K rewrites it: an earlier lesson's
    version of a function this lesson changes (Lesson 16 changes Lesson 11's Allocate). It is in place for steps < K,
    so a run before step K sees what a learner has, the earlier lesson's function, not a function missing."""
    out, cur, before = [], None, None
    for line in path.read_text().splitlines(keepends=True):
        m = re.match(r'\s*//@@ step (\d+)\s*$', line)
        if m: cur = int(m.group(1)); continue
        b = re.match(r'\s*//@@ before (\d+)\s*$', line)
        if b: before = int(b.group(1)); continue
        if re.match(r'\s*//@@ end\s*$', line): cur = None; before = None; continue
        if before is not None:
            if upto < before: out.append(line)
            continue
        if cur is None or cur <= upto: out.append(line)
    return ''.join(out)

def parse(text):
    passed = re.findall(r'^  ok        (.+?)\s*$', text, re.M)
    names = re.findall(r'^  (?:ok|waiting|skipped|FAILED|CRASHED)\s+(.+?)(?:   \(.*\))?\s*$', text, re.M)
    m = re.search(r'^  (\d+) of (\d+) passing\.', text, re.M)
    return {'passing': int(m.group(1)) if m else None, 'total': int(m.group(2)) if m else None, 'ok': passed, 'names': names,
            'listed': bool(names)}

def plain_name(demangled):
    """The name remove_defs finds a definition by, from a demangled symbol: 'FRG::Framework::App::State::MakeDevice(...)'
    -> 'App::State::MakeDevice'; a function template's 'FRG::Devices::Device const& FRG::Framework::(anonymous
    namespace)::Need<FRG::Devices::Device>(...)' -> 'Need'; a lambda inside a function -> that function. None for what
    is not FRG's."""
    d = re.sub(r'\[abi:[^\]]*\]', '', demangled.replace('(anonymous namespace)::', ''))
    if '::{lambda' in d: d = d[:d.index('::{lambda')]
    if re.search(r'operator\W', d.split('(')[0] + '('):                      # operators: qualified() knows them
        return qualified(re.sub(r'FRG::\w+::', '', d)) if 'FRG::' in d else None
    # cut at the outer parameter list: the first '(' at template depth 0
    depth = 0; cut = len(d)
    for i, ch in enumerate(d):
        if ch == '<': depth += 1
        elif ch == '>': depth -= 1
        elif ch == '(' and depth == 0 and not d[:i].endswith('operator'): cut = i; break
    head = d[:cut]
    head = re.sub(r'<[^<>]*(?:<[^<>]*(?:<[^<>]*>[^<>]*)*>[^<>]*)*>', '', head)   # template arguments, nested three deep
    # A return type before the name means a function template's instantiation (Need<Device>): the template's text
    # makes no code by itself, and its users go instead (removing it left a stray 'template <class T>').
    if ' ' in head: return None
    if 'FRG::' not in head and not head.startswith('FRG'): return None
    head = re.sub(r'^.*?FRG::\w+::', '', head)
    return head or None


def prune(v, rows, lesson, provided=frozenset()):
    """Removes from src/Reference.cpp every remaining definition that calls a removed one, until none does.

    Reference.cpp stands for "the lessons before this one, finished". A function no test names (one only the apps use,
    say) can still call a removed one, and the link would then list it as missing, which the learner, whose src holds
    only their own lessons, never sees. Each round compiles the file with one section per function, reads which
    function refers to each engine symbol now missing, and removes that function. A function of an earlier lesson that
    calls a later one is reported, not removed: that would be a fault in the lesson order."""
    lesson_of = {}
    for les, f, shown in rows:
        if les.isdigit(): lesson_of.setdefault(qualified(shown), int(les))
    shaderc = '-DFRG_HAS_SHADERC=1' if Path('/usr/include/shaderc/shaderc.hpp').exists() else ''
    full = CACHE / 'fullref.syms'
    stale = not full.exists() or (REF / 'refimpl.cpp').stat().st_mtime > full.stat().st_mtime
    if stale and WIN:
        tmp = Path(tempfile.mkdtemp())
        shutil.copytree(v / 'include', tmp / 'include')
        for h in (REF / 'include').rglob('*.hpp'): shutil.copy(h, tmp / 'include' / h.relative_to(REF / 'include'))
        shutil.copy(REF / 'refimpl.cpp', tmp / 'refimpl.cpp')
        msvcobj.compile(v, tmp / 'refimpl.cpp', tmp / 'full.obj', [tmp / 'include'])
        # Without MSVC's string literals (??_C@..., $SG...): no other object refers to them, so no lesson can miss one,
        # and their names hold the text, such as this machine's temporary folder with the user's name.
        write_whole(full, '\n'.join(sorted(s for s in msvcobj.Obj(tmp / 'full.obj').defined if not s.startswith(('??_C@', '$SG')))))
        shutil.rmtree(tmp)
    elif stale:
        tmp = Path(tempfile.mkdtemp())
        shutil.copytree(v / 'include', tmp / 'include')
        for h in (REF / 'include').rglob('*.hpp'): shutil.copy(h, tmp / 'include' / h.relative_to(REF / 'include'))
        shutil.copy(REF / 'refimpl.cpp', tmp / 'refimpl.cpp')
        sh(f'g++ -std=c++20 -g {shaderc} -I {tmp}/include -I third_party -I tests -c {tmp}/refimpl.cpp -o {tmp}/full.o', v, check=True)
        r = sh(f'nm --defined-only {tmp}/full.o', v, check=True)
        write_whole(full, '\n'.join(l.split()[-1] for l in r.stdout.splitlines() if l.split() and l.split()[-2] in 'TtWwVv'))
        shutil.rmtree(tmp)
    engine_syms = set(read_whole(full).split())
    src = v / 'src' / 'Reference.cpp'
    inversions = set()
    for round_ in range(30):
        o = v / 'build' / 'prune.o'
        o.parent.mkdir(exist_ok=True)
        if WIN:
            msvcobj.compile(v, 'src/Reference.cpp', o, ['include'])
            obj = msvcobj.Obj(o)
            undefined = obj.undefined
        else:
            sh(f'g++ -std=c++20 -g {shaderc} -ffunction-sections -I include -I third_party -I tests -c src/Reference.cpp -o {o}', v, check=True)
            undefined = {l.split()[-1] for l in sh(f'nm -u {o}', v).stdout.splitlines() if l.strip()}
        missing = (undefined & engine_syms) - provided      # what the answer defines is not missing: it is linked beside
        if not missing: break
        # objdump, not readelf: readelf cuts long section names short, and a long mangled name was then not found
        # (found 13 November: AsBuild's Build).
        rel = '' if WIN else sh(f'objdump -r {o}', v).stdout
        refs = obj.refs if WIN else {}              # function section -> the symbols it refers to
        section = None
        for line in rel.splitlines():
            m = re.match(r"RELOCATION RECORDS FOR \[\.text\.(\S+)\]:", line)
            if m: section = m.group(1); refs.setdefault(section, set()); continue
            if line.startswith('RELOCATION RECORDS'): section = None; continue
            parts = line.split()
            # A local function is referred to by its section (.text.<name>+offset): the same name.
            if section and len(parts) >= 3 and parts[0] != 'OFFSET':
                refs[section].add(re.sub(r'^\.text\.', '', re.split(r'[+-]0x', parts[2])[0]))
        # A function refers to a missing one directly, or through a template's instantiation (Result<X>'s destructor
        # calls X's, which is gone): a section that refers to a bad section is bad too (found 13 November, when
        # AsBuild's Build stayed in Lesson 01's reference through Result<AccelerationStructure>).
        bad = {s for s, r in refs.items() if r & missing}
        while True:
            more = {s for s, r in refs.items() if s not in bad and r & bad}
            if not more: break
            bad |= more
        users = bad
        names = set()
        for mangled in users:
            d = obj.gnu(mangled) if WIN else sh(f"c++filt '{mangled}'", v).stdout.strip()
            if d.startswith('std::') or ' std::' in d.split('(')[0] and 'FRG::' not in d.split('(')[0]: continue   # the library's: goes with its users
            # A class template's member instance (Result<Swapchain>::Result) has no definition in Reference.cpp: it goes
            # with its users. Counted as Result::Result, Lesson 10's, it was a false inversion (3 December, Windows resim 11).
            if '<' in d.split('(')[0].rsplit('::', 1)[0]: continue
            q = plain_name(d)
            if not q: continue
            if lesson_of.get(q, 10 ** 6) < lesson: inversions.add(q); continue
            names.add(q)
        if os.environ.get('FRG_SIM_DEBUG'):
            print(f'  prune round {round_}: {len(missing)} missing, {len(users)} bad sections, removing {sorted(names)[:40]}', file=sys.stderr)
            if len(users) < 30: print('   bad: ' + '; '.join((obj.gnu(u) if WIN else sh(f"c++filt '{u}'", v).stdout.strip())[:150] for u in users), file=sys.stderr)
        if not names: break
        before = src.read_text()
        r = subprocess.run([sys.executable, str(KIT / 'remove_defs.py'), str(src), str(src)] + sorted(names), capture_output=True, text=True)
        if src.read_text() == before: break           # only template instantiations left: nothing more to remove here
    if inversions:     # the reference would not link: an earlier lesson's function calls a later lesson's (found 3 November)
        raise SystemExit(f'  the reference has earlier-lesson functions that call later ones: {sorted(inversions)}; '
                         'write the call out in refimpl.cpp, as the earlier lesson does')
    (v / 'build' / 'prune.o').unlink(missing_ok=True)

def run(course, lesson, answer, out):
    lesson, answer, out = int(lesson), Path(answer), Path(out)
    out.mkdir(parents=True, exist_ok=True)
    table = CACHE / 'every.tsv'
    rows = every(course) if every_stale(course) else [l.split('\t') for l in read_whole(table).splitlines() if l.count('\t') == 2]
    # A row without a parameter list is a class's vtable (MissingReport names it by the class: "App"), needed because
    # its key function (the first virtual one not defined in the header) is missing: removing that function is enough,
    # and removing "App" would also match "~App(" (found 13 November).
    rows = [r for r in rows if '(' in r[2]]
    # The table gives a function the first lesson whose tests call it directly. Lesson 26 writes Image::Create, which
    # only its ImageBuilder::Build calls (26 lesson.md:376); Lesson 48's tests are the first to call it, so the table
    # said 48, and every lesson from 27 to 47 stopped on "ImageBuilder::Build calls a later one" (4 December).
    # Keyed by the whole signature, as every.tsv names a row, so a later overload keeps its own lesson (TF, 6 December).
    WRITTEN_IN = {'Image::Create(Device const&, MemoryAllocator&, ImageDesc const&)': '26'}
    rows = [[WRITTEN_IN.get(s, les), f, s] for les, f, s in rows]
    remove = sorted({qualified(shown) for les, f, shown in rows
                     if les.isdigit() and int(les) >= lesson and not f.endswith('.hpp')})
    # One name in two lessons (an overload written later) would be removed for both: say so rather than guess.
    by_name = {}
    for les, f, shown in rows:
        if les.isdigit() and not f.endswith('.hpp'): by_name.setdefault(qualified(shown), set()).add(int(les))
    split = {n for n, ls in by_name.items() if min(ls) < lesson <= max(ls)}
    if split:
        # Overloads of one name in different lessons: remove only the later ones, picked by a word of their parameters.
        remove = [n for n in remove if n not in split]
        for les, f, shown in rows:
            if les.isdigit() and int(les) >= lesson and not f.endswith('.hpp') and qualified(shown) in split:
                key = split_key(shown, [s for l_, f_, s in rows if qualified(s) == qualified(shown)])
                if not key: raise SystemExit(f'cannot tell the overloads of {qualified(shown)} apart')
                remove.append(key)
        remove = sorted(set(remove))
        print('  note: overloads kept apart by their parameters:', sorted(split))
    w = workdir(course)
    v = w / 'frg'
    ref = w / 'Reference.cpp'
    shutil.copy(REF / 'refimpl.cpp', ref)
    r = subprocess.run([sys.executable, str(KIT / 'remove_defs.py'), str(ref), str(v / 'src' / 'Reference.cpp')] + remove,
                       capture_output=True, text=True)
    if r.returncode: raise SystemExit(r.stderr)
    text = (v / 'src' / 'Reference.cpp').read_text()
    # ParsedArguments::Get<T>'s specialisations are written by a macro, one line each: remove those lines.
    if 'ParsedArguments::Get' in remove:
        text = re.sub(r'^FRG_ARGUMENTS_GET_\(.*\n', '', text, flags=re.M)
    # The pruned copy keeps helpers whose callers were removed; a learner's own src has no such helpers, so their
    # -Wunused-function warnings (TestEngine builds with -Wall -Wextra) would be the simulator's, not the learner's.
    # MSVC: cl /W3 has no unused-function warning (C4505 is level 4), and it would warn about a GCC pragma (C4068).
    if not WIN: text = '#pragma GCC diagnostic ignored "-Wunused-function"\n' + text
    (v / 'src' / 'Reference.cpp').write_text(text)
    # Before pruning: a reference header (a template written in its header) belongs to the earliest lesson that needs its functions.
    header_lesson = {}
    for les, f, shown in rows:
        if f.endswith('.hpp') and les.isdigit(): header_lesson[f] = min(header_lesson.get(f, 999), int(les))
    if len(header_lesson) < 4: raise SystemExit(f'only {len(header_lesson)} template headers in the function table: {sorted(header_lesson)}')
    for h in (REF / 'include').rglob('*.hpp'):
        rel = h.relative_to(REF / 'include').as_posix()           # Devices/ApiVersion.hpp, as MissingReport names it
        if header_lesson.get(rel, 999) < lesson: shutil.copy(h, v / 'include' / rel)
    prune(v, rows, lesson)
    left = [l.replace('  not found: ', '') for l in r.stderr.splitlines() if 'not found' in l]
    left = [n for n in left if n != 'ParsedArguments::Get']
    if left: raise SystemExit(f'  the reference has no definition found for: {left}')
    files = [p for p in answer.rglob('*') if p.is_file()]
    # A function the answer defines must not also come from the reference, even one no test names (a constructor
    # only the engine's own code calls, say): compile the answer's sources as they end, and remove what they define.
    shaderc = '-DFRG_HAS_SHADERC=1' if Path('/usr/include/shaderc/shaderc.hpp').exists() else ''
    own = set()
    provided = set()      # the answer's own symbols, mangled: functions in the reference that call them keep them
    tmpinc = Path(tempfile.mkdtemp())
    shutil.copytree(v / 'include', tmpinc / 'include')
    for p in files:
        rel = p.relative_to(answer)
        if rel.parts[0] == 'include':
            (tmpinc / rel).write_text(assemble(p, 10 ** 6))
    for p in files:
        rel = p.relative_to(answer)
        if rel.parts[0] != 'src': continue
        (tmpinc / 'a.cpp').write_text(assemble(p, 10 ** 6))
        # src/<Module>/X.cpp includes "Pch.hpp" first: its module's, found beside it in the learner's tree
        pch = f'-iquote {v}/src/{rel.parts[1]}' if len(rel.parts) > 2 else ''
        if WIN:
            msvcobj.compile(v, tmpinc / 'a.cpp', tmpinc / 'a.obj', [tmpinc / 'include'] + ([v / 'src' / rel.parts[1]] if len(rel.parts) > 2 else []))
            obj = msvcobj.Obj(tmpinc / 'a.obj')
            provided |= obj.own
            mine = [obj.gnu(n) for n in obj.own]
        else:
            mine = None
        if not WIN: sh(f'g++ -std=c++20 -g {shaderc} {pch} -I {tmpinc}/include -I third_party -I tests -c {tmpinc}/a.cpp -o {tmpinc}/a.o', v, check=True)
        for line in [] if WIN else sh(f'nm --defined-only {tmpinc}/a.o', v).stdout.splitlines():
            parts = line.split()
            if len(parts) == 3 and parts[1] == 'T': provided.add(parts[2])
        lines = ['0 T ' + m for m in mine] if WIN else sh(f'nm --defined-only -C {tmpinc}/a.o', v).stdout.splitlines()
        for line in lines:
            parts = line.split(' ', 2)
            # T only: a W symbol is an inline function or a template from a header, emitted wherever it is used, so
            # not something the answer wrote (LogMessage::operator<<(const std::string&) is one; counting it removed
            # every LogMessage::operator<< from the reference).
            if len(parts) == 3 and parts[1] == 'T' and parts[2].startswith('FRG::'):
                shown = re.sub(r'^FRG::\w+::', '', parts[2])
                name = qualified(shown)
                # An overload of a name an earlier lesson also has (NameOf(ErrorCode) beside NameOf(LogLevel)): remove
                # only this overload from the reference, by a word of its parameters.
                # A function of an earlier lesson that the answer rewrites whole (Lesson 16 changes Lesson 11's Allocate)
                # is one name in one lesson: it goes from the reference by name, as any function the answer defines.
                if name in split and split_key(shown, [s for l_, f_, s in rows if qualified(s) == name]):
                    name = split_key(shown, [s for l_, f_, s in rows if qualified(s) == name])
                own.add(name)
    shutil.rmtree(tmpinc)
    own = sorted(n for n in own if '(anonymous namespace)' not in n and n not in remove)
    if own:
        src_ref = v / 'src' / 'Reference.cpp'
        r = subprocess.run([sys.executable, str(KIT / 'remove_defs.py'), str(src_ref), str(src_ref)] + own, capture_output=True, text=True)
        prune(v, rows, lesson, frozenset(provided))
    steps = sorted({s for p in files for s in split_answer(p)[1]})
    chunks = {s: {p.relative_to(answer).as_posix(): ''.join(split_answer(p)[1].get(s, [])) for p in files
                  if s in split_answer(p)[1]} for s in steps}
    (out / 'chunks.json').write_text(json.dumps(chunks, indent=1))
    summary = {}
    def place(upto):
        for p in files:
            rel = p.relative_to(answer)
            dst = v / rel
            dst.parent.mkdir(parents=True, exist_ok=True)
            text = assemble(p, upto)
            if not dst.exists() or dst.read_text() != text: dst.write_text(text)
    for k in [0] + steps:
        place(k)
        r = test_engine(v, str(lesson))
        name = f'step-{k}.txt'
        (out / name).write_text(r.stdout + (('\n[stderr]\n' + r.stderr) if r.stderr.strip() else ''))
        stubs = v / 'build' / 'stubs.log'
        if 'Not implemented yet' in r.stdout and stubs.exists():      # why the stand-ins did not link: for the maintainer
            (out / f'step-{k}.stubs.log').write_text(stubs.read_text())
        summary[k] = parse(r.stdout)
        print(f'  step {k:2d}: {summary[k]["passing"]} of {summary[k]["total"]}')
    place(10 ** 6)
    r = test_engine(v, str(lesson))
    (out / 'final.txt').write_text(r.stdout + r.stderr)
    if os.environ.get('SIM_SANITIZE'):   # the same, built with the sanitizers: what TestEngine's sanitize mode says
        r3 = test_engine(v, str(lesson), 'sanitize')
        (out / 'final-sanitize.txt').write_text(r3.stdout + r3.stderr)
    r2 = test_engine(v, str(lesson), 'upto')
    (out / 'upto.txt').write_text(r2.stdout + r2.stderr)
    summary['final'] = parse(r.stdout)
    # When nothing is missing, TestEngine runs the tests together and prints only the count. Every test passed then,
    # so the passing names are all the names an earlier step listed.
    fill_passing(summary)
    summary['upto'] = {'rc': r2.returncode, 'tail': r2.stdout.strip().splitlines()[-3:]}
    (out / 'summary.json').write_text(json.dumps(summary, indent=1))
    print(f'  final: {summary["final"]["passing"]} of {summary["final"]["total"]};  upto exit {r2.returncode}')
    shutil.rmtree(w)

def fill_passing(summary):
    """The passing names TestEngine did not print. When nothing is missing, it runs the tests together: if every test
    passed it prints only the count, and if some failed it lists only those. Either way the passing names are step 0's
    names less the ones listed as failing."""
    first = summary[0] if 0 in summary else summary['0']
    every_name = first['names']
    for key, s_ in summary.items():
        if not isinstance(s_, dict) or 'passing' not in s_ or s_['passing'] is None: continue
        if not s_['listed'] and s_['passing'] == s_['total']:
            if len(every_name) != s_['total']: raise SystemExit(f'step {key}: {s_["total"]} tests, but step 0 listed {len(every_name)}')
            s_['ok'] = list(every_name)
        elif s_['listed'] and not s_['ok'] and s_['passing'] > 0:
            # only failures listed: each listed name failed, every other name passed
            if len(s_['names']) != s_['total'] - s_['passing']:
                raise SystemExit(f'step {key}: {s_["passing"]} of {s_["total"]} passing, but {len(s_["names"])} names listed')
            s_['ok'] = [n for n in every_name if n not in s_['names']]
            s_['only_failures'] = True

if __name__ == '__main__':
    if sys.argv[1] == 'refill':   # python3 simulate.py refill OUT: fill_passing on a summary already written
        f = Path(sys.argv[2]) / 'summary.json'
        d = json.loads(f.read_text())
        fill_passing(d)
        f.write_text(json.dumps(d, indent=1))
        raise SystemExit(0)
    if sys.argv[1] == 'every':
        rows = every(sys.argv[2]); print(f'  {len(rows)} functions')
    elif sys.argv[1] == 'run':
        run(*sys.argv[2:6])
