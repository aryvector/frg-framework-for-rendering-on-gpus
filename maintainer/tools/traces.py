#!/usr/bin/env python3
"""traces.py NN: proves a lesson's traces (maintainer/RULES.md rule 2 applied to traces). Run through heavy.py:
    python3 maintainer/tools/heavy.py python3 maintainer/tools/traces.py 05
It reads reference/lessons/NN/renders/traces.cpp (and, if there, renders/variants.py) and checks, in order:
 1. every code block on the page (lesson.md) is the body of one TRACE in traces.cpp, character for character once the
    CHECK and WRONG lines are dropped, or is listed in variants.py NOT_CODE with the reason it cannot run;
 2. traces.cpp builds against the lesson's answer (answer/include first) and the reference engine, and every CHECK holds;
 3. each wrong version in variants.py VARIANTS (one text change to a header or refimpl.cpp, applied to a copy) builds,
    and every WRONG line for it holds: what the page says that wrong version does is what it does;
 4. each snippet in variants.py COMPILES gives what the page says the compiler gives (ok, an error, a warning).
The report goes to renders/traces.out (or to the file named by TRACES_OUT, if set). Exit 0 only when all of it holds.

variants.py may define:
    NOT_CODE = {'first line of the block': 'why it is not run', ...}   # a schematic, a shell command, Windows-only code
    VARIANTS = [('name', 'answer:Core/UniqueHandle.hpp' or 'answer:src/Core/Log.cpp' or 'refimpl' or 'include:Core/X.hpp',
                 'old text', 'new text'), ...]   # a function the lesson's answer defines: change answer:src/..., not refimpl
    COMPILES = [('name', 'code of a whole .cpp', 'ok' or 'error' or 'warning', 'text the output must hold or ""'
                 [, 'clang++']), ...]   # g++ unless a fifth field names another compiler
"""
import fcntl, hashlib, os, re, runpy, shutil, subprocess, sys, time
from pathlib import Path
from frgpaths import COURSE_DIR, REF_DIR, REPO_DIR, SCRATCH_DIR, cxx_define   # the repo's folders (maintainer/tools/frgpaths.py)

N = sys.argv[1]
C = Path(COURSE_DIR); B = Path(REF_DIR); L = B / 'lessons' / N; R = L / 'renders'
T = Path(f'{SCRATCH_DIR}/traces'); REF = T / 'ref'; W = T / N
HERE = Path(__file__).resolve().parent
SDK = os.environ.get('VULKAN_SDK', '')
WIN = os.name == 'nt'
# Windows (3 Dec 2026, the learner's machine): cl from VS 2026 with TestEngine.bat's flags, so the pages quote cl.
# Linux: g++ with TestEngine.sh's flags. I(), OBJ, EXE, QUIET and compile_only() hide the difference.
CXX = 'cl' if WIN else 'g++'
if WIN:
    # TestEngine.bat's flags, except /Z7 for /Zi: /Zi writes vc140.pdb in the current folder, which two traces.py runs
    # (or two cl in one run) then share (C1041, measured 3 Dec); /Z7 keeps the debug information in each .obj.
    FLAGS = ['/nologo', '/std:c++20', '/EHsc', '/Z7', '/W3', '/bigobj', '/D_CRT_SECURE_NO_WARNINGS', '/wd5046',
             '/external:I', str(C / 'frg' / 'third_party'), '/external:W0', '/I', str(HERE),
             '/I', REPO_DIR, cxx_define()]   # traces.cpp includes "course/..." and names files through FRGP_REPO
else:
    FLAGS = ['-std=c++20', '-g', '-Wall', '-Wextra', '-Wno-missing-field-initializers', '-isystem', str(C / 'frg' / 'third_party'),
             '-I', str(HERE), '-I', REPO_DIR, cxx_define(gnu=True)]
def I(d): return ['/I' if WIN else '-I', str(d)]
OBJ, EXE, QUIET = ('.obj', '.exe', ['/w']) if WIN else ('.o', '', ['-w'])
def compile_only(src, obj): return ['/c', str(src), '/Fo:' + str(obj)] if WIN else ['-c', str(src), '-o', str(obj)]
def output(r): return r.stdout + r.stderr   # cl writes its diagnostics to stdout, g++ to stderr
# shaderc as TestEngine finds it: the SDK's, else the system's (Lesson 21's runtime GLSL compiler)
if WIN:
    VKLIB = SDK + '\\Lib'
    FLAGS += ['/I', SDK + '\\Include']
    LIBS = ['vulkan-1.lib']
    if os.path.isfile(SDK + '\\Include\\shaderc\\shaderc.hpp'):
        FLAGS += ['/DFRG_HAS_SHADERC=1']; LIBS += ['shaderc_shared.lib']
elif SDK and os.path.isfile(SDK + '/include/shaderc/shaderc.hpp'):
    FLAGS += ['-I', SDK + '/include', '-DFRG_HAS_SHADERC=1']
    LIBS = ['-L' + SDK + '/lib', '-Wl,-rpath,' + SDK + '/lib', '-lshaderc_shared', '-lvulkan']
elif any(os.path.isfile(d + '/include/shaderc/shaderc.hpp') for d in ('/usr', '/usr/local')):
    FLAGS += ['-DFRG_HAS_SHADERC=1']
    LIBS = ['-lshaderc', '-lvulkan']
else:
    LIBS = ['-lvulkan']
out = []
def say(s=''):
    print(s, flush=True); out.append(s)

def blocks(md):
    """The fenced code blocks of lesson.md, as (line number, text)."""
    res, lines, i = [], md.split('\n'), 0
    while i < len(lines):
        if lines[i].startswith('```'):
            j = i + 1
            while j < len(lines) and not lines[j].startswith('```'): j += 1
            res.append((i + 1, '\n'.join(l.rstrip() for l in lines[i + 1:j]).strip('\n')))
            i = j
        i += 1
    return res

def paren_balance(line):
    """( minus ) on one line, outside string and character literals and // comments."""
    n, i, q = 0, 0, None
    while i < len(line):
        c = line[i]
        if q:
            if c == '\\': i += 1
            elif c == q: q = None
        elif c in '"\'': q = c
        elif line.startswith('//', i): break
        elif c == '(': n += 1
        elif c == ')': n -= 1
        i += 1
    return n

def traces(src):
    """Each TRACE(name) body, with its CHECK/WRONG/set-up lines dropped and one level of indent removed; and each
    //== block region as it is. A TRACE whose name starts byhand_ is run but is not page code."""
    res = {}
    for m in re.finditer(r'^TRACE\((\w+)\)\s*\n\{\n', src, re.M):
        depth, k = 1, m.end()
        while depth:
            # braces inside strings and character literals would miscount: traces keep them out of literals
            depth += {'{': 1, '}': -1}.get(src[k], 0); k += 1
        body = src[m.end():k - 1].split('\n')
        keep, open_ = [], 0
        for l in body:
            # a CHECK or WRONG may run over several lines: drop every line until its parentheses close
            if open_ or re.match(r'\s*(CHECK|WRONG)\(', l):
                open_ += paren_balance(l)
                continue
            if not l.rstrip().endswith('//~'): keep.append(l)
        keep = [l[4:] if l.startswith('    ') else l.strip() if not l.strip() else l for l in keep]
        res[m.group(1)] = '\n'.join(l.rstrip() for l in keep).strip('\n')
    for m in re.finditer(r'^[ \t]*//== block (\w+)\n(.*?)^[ \t]*//== end\n', src, re.M | re.S):
        res['block_' + m.group(1)] = '\n'.join(l.rstrip() for l in m.group(2).split('\n')).strip('\n')
    return res

def run(cmd, **kw):
    # LC_ALL=C: GCC then quotes with ' as the pages do, not with the curly quotes of a UTF-8 locale
    kw.setdefault('env', {**os.environ, 'LC_ALL': 'C'})
    return subprocess.run(cmd, capture_output=True, text=True, **kw)

def reference_include():
    """The course's headers with the reference engine's over them, as reftest.sh lays them out. One folder per content
    (include-<hash>), made once under the lock and never changed: writers running at the same time share it safely."""
    h = hashlib.sha1()
    for root in (C / 'frg' / 'include', B / 'engine_reference' / 'include'):
        for f in sorted(root.rglob('*')):
            if f.is_file(): h.update(str(f.relative_to(root)).encode()); h.update(f.read_bytes())
    inc = REF / f'include-{h.hexdigest()[:16]}'
    REF.mkdir(parents=True, exist_ok=True)
    with open(REF / 'build.lock', 'w') as lock:
        fcntl.flock(lock, fcntl.LOCK_EX)
        if not inc.exists():
            part = REF / (inc.name + '.part'); shutil.rmtree(part, ignore_errors=True)
            shutil.copytree(C / 'frg' / 'include', part)
            shutil.copytree(B / 'engine_reference' / 'include', part, dirs_exist_ok=True)
            os.replace(part, inc)
    return inc

def reference_object(inc, refimpl_text=None, tag='ref'):
    """refimpl.cpp compiled once per content of it and its headers; kept in work/scratch/traces/ref."""
    text = refimpl_text if refimpl_text is not None else (B / 'engine_reference' / 'refimpl.cpp').read_text()
    h = hashlib.sha1(text.encode())
    for f in sorted(inc.rglob('*.hpp')): h.update(f.read_bytes())
    h.update(' '.join(FLAGS).encode())
    obj = REF / f'{tag}-{h.hexdigest()[:16]}{OBJ}'
    with open(REF / 'build.lock', 'w') as lock:
        fcntl.flock(lock, fcntl.LOCK_EX)
        if not obj.exists():
            src = REF / f'{tag}.cpp'; src.write_text(text)
            part = Path(str(obj) + '.part' + OBJ)
            r = run([CXX] + FLAGS + QUIET + I(inc) + I(C / 'frg' / 'src') + compile_only(src, part))
            if r.returncode:
                say('refimpl.cpp does not build:'); say(output(r)[:3000]); raise SystemExit('refimpl.cpp does not build')
            os.replace(part, obj)
    return obj

def answer_objects(inc_dirs, changed=None):
    """The lesson answer's own .cpp files (answer/src), compiled. They are linked before refimpl.cpp's object with
    --allow-multiple-definition, so the answer's definitions are the ones that run (Lesson 05's review, G4: before, the
    reference engine's copy of the same functions ran). changed = {'src/X.cpp': text} for a wrong version of one file."""
    src_root = L / 'answer' / 'src'
    objs = []
    if not src_root.exists(): return objs
    for f in sorted(src_root.rglob('*.cpp')):
        rel = 'src/' + f.relative_to(src_root).as_posix()
        text = (changed or {}).get(rel, f.read_text())
        # A "//@@ before K" region is an earlier lesson's version of a function that a later step replaces (the
        # simulation shows it until step K): the finished answer leaves it out (Lesson 16's writer).
        text = re.sub(r'^//@@ before \d+\n.*?^//@@ end\n', '', text, flags=re.M | re.S)
        h = hashlib.sha1(text.encode())
        for d in inc_dirs:
            for hh in sorted(Path(d).rglob('*.hpp')): h.update(hh.read_bytes())
        obj = W / 'answer-objs' / f'{f.stem}-{h.hexdigest()[:12]}{OBJ}'
        if not obj.exists():
            obj.parent.mkdir(parents=True, exist_ok=True)
            tmp = obj.with_suffix('.cpp'); tmp.write_text(text)
            module = f.parent.relative_to(src_root)
            incs = sum((I(i) for i in inc_dirs), []) + I(C / 'frg' / 'src' / module) + I(f.parent)
            r = run([CXX] + FLAGS + QUIET + incs + compile_only(tmp, obj))
            if r.returncode:
                say(f'  the answer\'s {rel} does not build:'); say('    ' + '\n    '.join(l for l in output(r).splitlines() if 'error' in l)[:2000])
                return None
        objs.append(obj)
    return objs

def build(name, inc_dirs, objs, src_text):
    """traces.cpp (or a variant of it) built and linked; returns the program's path or None."""
    d = W / name; shutil.rmtree(d, ignore_errors=True); d.mkdir(parents=True)
    src = d / 'traces.cpp'; src.write_text(src_text)
    incs = sum((I(i) for i in inc_dirs), [])
    exe = d / ('traces' + EXE)
    if WIN:
        # /FORCE:MULTIPLE keeps the first definition in link order, as --allow-multiple-definition does: the answer's
        # objects come before refimpl's, so the answer's functions are the ones that run (LNK4006/4088 expected).
        cmd = [CXX] + FLAGS + incs + I(R) + [str(src)] + [f'/Fo:{d}\\', f'/Fd:{d}\\'] + [str(o) for o in objs] + \
              [f'/Fe:{exe}', '/link', '/LIBPATH:' + VKLIB, '/FORCE:MULTIPLE', '/IGNORE:4006,4088'] + LIBS
    else:
        cmd = [CXX] + FLAGS + incs + ['-I', str(R), str(src)] + [str(o) for o in objs] + ['-Wl,--allow-multiple-definition'] + LIBS + ['-o', str(exe)]
    r = run(cmd)
    if r.returncode or not exe.exists():
        say(f'  {name}: does not build'); say('    ' + '\n    '.join(l for l in output(r).splitlines() if 'error' in l)[:2000])
        return None
    warn = [l for l in output(r).splitlines() if ('warning:' in l or ': warning C' in l) and src.name in l]
    for w in warn: say(f'  {name}: warning in traces.cpp: {w.split("warning", 1)[1].lstrip(" :").strip()}')
    return exe

def check():
    ok = True
    md = (L / 'lesson.md').read_text()
    src_path = R / 'traces.cpp'
    if not src_path.exists():
        say(f'Lesson {N}: no renders/traces.cpp'); sys.exit(1)
    src = src_path.read_text()
    spec = runpy.run_path(str(R / 'variants.py')) if (R / 'variants.py').exists() else {}
    not_code, variants, compiles = spec.get('NOT_CODE', {}), spec.get('VARIANTS', []), spec.get('COMPILES', [])
    tr = traces(src)
    say(f'Lesson {N}: {len(tr)} traces in traces.cpp, {len(variants)} wrong versions, {len(compiles)} compile checks')

    # 1. the page's code blocks against the traces
    say('1. page code blocks')
    bodies = {v: k for k, v in tr.items()}
    used = set()
    for line, text in blocks(md):
        first = text.split('\n')[0].strip() if text else ''
        if text in bodies:
            used.add(bodies[text]); say(f'  line {line}: trace {bodies[text]}')
        elif first in not_code:
            say(f'  line {line}: not run ({not_code[first]})')
        else:
            ok = False; say(f'  line {line}: NOT A TRACE: {first[:80]}')
    for k in tr:
        if k not in used and not k.startswith('byhand_'):
            ok = False; say(f'  trace {k}: is on no page block (the page and traces.cpp differ)')
    say(f'  run but not page code: {", ".join(k for k in tr if k.startswith("byhand_")) or "none"}')

    # 2. the answer
    say('2. with the answer')
    inc = reference_include()
    ans = L / 'answer' / 'include'
    incdirs = ([ans] if ans.exists() else []) + [inc, C / 'frg' / 'src']
    refobj = reference_object(inc)
    ansobjs = answer_objects(incdirs)
    if ansobjs is None: ok = False; ansobjs = []
    say(f'  the answer\'s own files linked first: {len(ansobjs)} ({", ".join(o.stem.rsplit("-", 1)[0] for o in ansobjs) or "none: header-only or no answer/src"})')
    exe = build('answer', incdirs, ansobjs + [refobj], src)
    if exe:
        r = run([str(exe)], cwd=W / 'answer', timeout=600)
        say('  ' + '\n  '.join(r.stdout.strip().splitlines()[-40:]))
        if r.returncode: say(f'  exit code {r.returncode}; stderr:\n    ' + '\n    '.join(r.stderr.strip().splitlines()[-20:]))
        ok &= r.returncode == 0
    else: ok = False

    # 3. the wrong versions
    named = set(re.findall(r'WRONG\("([^"]+)"', src))
    say('3. wrong versions')
    for v in variants:
        name, where, old, new = v
        if name not in named: ok = False; say(f'  {name}: no WRONG line checks it'); continue
        if where == 'refimpl':
            text = (B / 'engine_reference' / 'refimpl.cpp').read_text()
            if text.count(old) != 1: ok = False; say(f'  {name}: the text to change occurs {text.count(old)} times in refimpl.cpp'); continue
            objs, dirs = ansobjs + [reference_object(inc, text.replace(old, new), 'var')], incdirs
        elif where.startswith('answer:src/'):
            rel = where.split(':', 1)[1]
            text = (L / 'answer' / rel).read_text()
            if text.count(old) != 1: ok = False; say(f'  {name}: the text to change occurs {text.count(old)} times in {where}'); continue
            vobjs = answer_objects(incdirs, {rel: text.replace(old, new)})
            if vobjs is None: ok = False; continue
            objs, dirs = vobjs + [refobj], incdirs
        else:
            kind, rel = where.split(':', 1)
            base = (ans if kind == 'answer' else inc) / rel
            text = base.read_text()
            if text.count(old) != 1: ok = False; say(f'  {name}: the text to change occurs {text.count(old)} times in {where}'); continue
            vi = W / ('inc-' + name); shutil.rmtree(vi, ignore_errors=True); (vi / rel).parent.mkdir(parents=True)
            (vi / rel).write_text(text.replace(old, new))
            objs, dirs = ansobjs + [refobj], [vi] + incdirs
        exe = build('v-' + name, dirs, objs, src)
        if exe:
            r = run([str(exe)], cwd=exe.parent, env={**os.environ, 'LC_ALL': 'C', 'TRACE_VARIANT': name}, timeout=600)
            say('  ' + '\n  '.join(r.stdout.strip().splitlines()[-12:]))
        shutil.rmtree(W / ('v-' + name), ignore_errors=True)   # an .exe and /Z7 objects, about 38 MB per variant
        ok &= bool(exe) and r.returncode == 0
    for n in named - {v[0] for v in variants}: ok = False; say(f'  WRONG("{n}") names no wrong version in variants.py')

    # 4. what the compiler says
    say('4. compile checks')
    for entry in compiles:
        name, code, expect, text = entry[:4]
        cxx = entry[4] if len(entry) > 4 else CXX   # a fifth field names another compiler: 'clang++'
        d = W / ('c-' + name); shutil.rmtree(d, ignore_errors=True); d.mkdir(parents=True)
        (d / 'c.cpp').write_text(code)
        if cxx == 'cl':
            r = run([cxx] + FLAGS + sum((I(i) for i in incdirs), []) + ['/Zs', str(d / 'c.cpp')])
        elif WIN and cxx == 'g++':
            ok = False; say(f'  {name} [g++]: NOT RUN: no g++ on this machine; the page must quote cl'); continue
        else:   # g++ on Linux; clang++ (on Windows inside the MSVC environment: cl's headers and library)
            flags = ['-std=c++20', '-Wall', '-Wextra', '-Wno-missing-field-initializers', '-isystem', str(C / 'frg' / 'third_party'),
                     '-I', str(HERE)] + (['-I', SDK + '\\Include'] if WIN else [])
            r = run([cxx] + flags + sum((['-I', str(i)] for i in incdirs), []) + ['-fsyntax-only', str(d / 'c.cpp')])
        said = output(r)
        shutil.rmtree(d, ignore_errors=True)
        got ='error' if r.returncode else ('warning' if re.search(r'warning:|: warning C\d', said) else 'ok')
        good = got == expect and (text in said)
        ok &= good
        line = next((l for l in said.splitlines() if re.search(r'error:|warning:|: (error|warning) C\d', l)), '')
        # cl's line is "path(5): error C2397: text": keep the C-number, the page quotes it (17-REVIEW G2, 3 December).
        shown = re.sub(r'^.*?\(\d+(,\d+)?\): (?=(fatal )?(error|warning) C\d)', '', line) if re.search(r': (fatal )?(error|warning) C\d', line) \
            else line.split(': ', 2)[-1]
        say(f'  {name} [{cxx}]: {"as the page says" if good else "NOT as the page says"} ({got}{": " + shown if line else ""})')

    return ok

def main():
    """check(), with the report written however it ends: a build failure or a hang (TimeoutExpired) ends it
    SOMETHING DOES NOT HOLD, so an earlier run's ALL HOLD never stays in place. A killed run (TerminateProcess: a tool
    timeout, TaskStop) skips finally: the RUNNING line written first then stays (TR2 E1)."""
    ok = False
    # TRACES_OUT: a read-only run (endcheck.py) writes the report there and leaves the bundle's renders/traces.out alone
    report = Path(os.environ.get('TRACES_OUT') or R / 'traces.out')
    report.write_text(f'RUNNING since {time.strftime("%Y-%m-%d %H:%M:%S")}: not finished\n')
    try:
        ok = check()
        say('ALL HOLD' if ok else 'SOMETHING DOES NOT HOLD')
    except BaseException as e:
        say(f'SOMETHING DOES NOT HOLD: {type(e).__name__}' + (f': {e}' if str(e) else '')); raise
    finally:
        report.write_text('\n'.join(out) + '\n')
    sys.exit(0 if ok else 1)

if __name__ == '__main__':
    main()
