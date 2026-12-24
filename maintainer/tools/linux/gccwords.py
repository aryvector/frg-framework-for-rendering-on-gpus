#!/usr/bin/env python3
"""gccwords.py [NN...]: GCC's words for the compiler errors and warnings the pages quote from MSVC. Compiles each snippet
of a lesson's renders/variants.py COMPILES with g++ and pairs it, by name, with what cl said (renders/traces.out,
recorded on Windows). Writes renders/gcc.out, one line per snippet whose C-number lesson.md quotes:
    C2280<tab>cl's words<tab>GCC's words, or "nothing"
lesson.py shows it to Linux readers. A quoted number with no snippet is printed: it needs one, or a word by hand."""
import re, runpy, subprocess, sys, tempfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent.parent))
from frgpaths import COURSE_DIR, REF_DIR, TOOLS_DIR

L, C = Path(REF_DIR) / 'lessons', Path(COURSE_DIR)
# The numbers whose lesson has no snippet of its own: (cl's words, a snippet that brings GCC's), for any lesson.
SHARED = {
    'C2382': ('redefinition; different exception specifications', 'void F() noexcept;\nvoid F() {}\n'),
    'C2995': ('function template has already been defined',
              'template <class T> struct H { void Reset(); };\ntemplate <class T> void H<T>::Reset() {}\ntemplate <class T> void H<T>::Reset() {}\n'),
    'C2244': ('unable to match function definition to an existing declaration',
              'template <class T> struct H { int Get() const; };\ntemplate <class T> int H<T>::Get() { return 0; }\n'),
    'C5037': ('an out-of-line definition of a member of a class template cannot have default arguments',
              'template <class T> struct H { void Reset(int v = 0); };\ntemplate <class T> void H<T>::Reset(int v = 0) {}\n'),
    'C2338': ("static assertion failed: 'Move must be noexcept: ...'", 'static_assert(1 == 2, "Move must be noexcept: ...");\n'),
    'C5267': ('definition of implicit copy constructor is deprecated because it has a user-provided destructor (only with /w15267)',
              'struct H { ~H() {} };\nvoid F() { H a; H b(a); (void)b; }\n'),
    'C4062': ("enumerator 'E::C' in switch of enum 'E' is not handled (only when it is turned on)",
              'enum class E { A, B, C };\nint F(E e) { switch (e) { case E::A: return 1; case E::B: return 2; } return 0; }\n'),
    'C4715': ('not all control paths return a value', 'int F(bool b) { if (b) return 1; }\n'),
    'C4334': ("'<<': result of 32-bit shift implicitly converted to 64 bits (was 64-bit shift intended?)",
              '#include <cstdint>\nuint64_t F(uint32_t n) { return 1 << n; }\n'),
    'C4506': ('no definition for inline function', 'inline int F();\nint G() { return F(); }\n'),
    'LNK2005': ('already defined in a.obj', 'int F() { return 0; }\n'),   # linked with itself: two definitions
}
HERE_ONLY = {('26', 'LNK2019'): 'a macro of <windows.h>: it cannot happen on Linux', ('10', 'LNK1169'): "LNK2005's last line"}
CODE = re.compile(r'\b(?:C|LNK)\d{4}\b')


def gcc(lesson, code, link=False):
    with tempfile.TemporaryDirectory() as t:
        src = Path(t, 'c.cpp'); src.write_text(code)
        dirs = [lesson / 'answer/include', lesson / 'renders', Path(REF_DIR) / 'engine_reference/include', C / 'frg/include', C / 'frg/tests',
                C / 'frg/src', TOOLS_DIR]
        r = subprocess.run(['g++', '-std=c++20', '-Wall', '-Wextra', '-Wno-missing-field-initializers', '-Wno-unknown-pragmas', '-c', '-o', '/dev/null',
                            '-fdiagnostics-color=never', '-isystem', str(C / 'frg/third_party'), '-DFRG_HAS_SHADERC=1']
                           + [f'-I{d}' for d in dirs] + [str(src)], capture_output=True, text=True, errors='replace')
        if link: r = subprocess.run(['g++', str(src), str(src), '-shared', '-fPIC', '-o', t + '/x'], capture_output=True, text=True)
    lines = [l for l in r.stderr.splitlines() if re.search(r'(error|warning): ', l)]
    line = next((l for l in lines if 'error: ' in l), lines[0] if lines else '')
    if link: line = 'error: ' + re.search(r'multiple definition of [^;]*', r.stderr).group()
    return re.sub(r'^.*?((?:fatal )?(?:error|warning): )', r'\1', line) or 'nothing'


def one(lesson):
    page = (lesson / 'lesson.md').read_text()
    quoted = set(CODE.findall(page))
    variants, traces = lesson / 'renders/variants.py', lesson / 'renders/traces.out'
    rows, seen = [], set()
    said = {}
    if quoted and variants.exists() and traces.exists():
        said = dict(re.findall(r'^  (\S.*?) \[cl\]: .*?\((?:ok|error|warning): (.*)\)$', traces.read_text(), re.M))
        for entry in runpy.run_path(str(variants)).get('COMPILES', []):
            m = CODE.search(said.get(entry[0], ''))
            if m and m.group() in quoted and len(entry) == 4:
                row = (m.group(), re.sub(r'^.*?C\d{4}: ', '', said[entry[0]]), gcc(lesson, entry[1]))
                if row not in rows: rows.append(row)
                seen.add(m.group())
    for n in sorted(quoted - seen):
        if n in SHARED: rows.append((n, SHARED[n][0], gcc(lesson, SHARED[n][1], n.startswith('LNK')))); seen.add(n)
        elif (lesson.name, n) in HERE_ONLY: seen.add(n)
    out = lesson / 'renders/gcc.out'
    if rows: out.write_text(''.join('\t'.join(r) + '\n' for r in rows))
    else: out.unlink(missing_ok=True)
    return lesson.name, len(quoted), len(rows), sorted(quoted - seen)


if __name__ == '__main__':
    todo = [d for d in sorted(L.iterdir()) if (d / 'lesson.md').exists() and (not sys.argv[1:] or d.name in sys.argv[1:])]
    with ThreadPoolExecutor(4) as ex: done = [r for r in ex.map(one, todo) if r[1]]
    for name, q, n, lack in done:
        if lack: print(f'{name}: no snippet for {" ".join(lack)}')
    print(f'{sum(r[1] for r in done)} numbers quoted in {len(done)} lessons; {sum(r[1] - len(r[3]) for r in done)} have GCC\'s words')
