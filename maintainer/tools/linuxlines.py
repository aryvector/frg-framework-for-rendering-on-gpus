"""linuxlines.py [--bundle B] [--course C] [--out DIR] [--sizes FILE] NN|A-B ...  |  --selftest
For each lesson, every line that names Linux or its tools, or carries a mark of a Linux run, in what a writer of that
lesson must port (W8, PREP-BRIEF D, 6 December 2026):
  page     the bundle's lessons/NN/lesson.md
  fixits   the bundle's fixits/NN?/page.md and the course's fixit/NN?-*/ (the learner reads those files)
  renders  the bundle's lessons/NN/renders/ (text files, subfolders too; __pycache__ skipped). A .sh file is ONE hit
           ("shell script, N lines": the whole file is converted), its lines are not listed one by one.
  answer   the bundle's lessons/NN/answer/ (text files)
  specs    the course's shader-specs/lessonNN.spec, lessonNN-*.spec and every shader-specs/X.spec lesson.md names
A file is read as endcheck reads it (endcheck.as_text): UTF-16 when it starts with a BOM (PowerShell 5.1's '>'), else
UTF-8, else cp1252 (replacement characters for its unused bytes); one with NUL bytes and no BOM is binary and skipped. Every file not read as plain UTF-8, and
every binary of a kind not in BINARY, is listed: a last section of NN.txt (only when there is such a file) and a line
on stdout.
Writes DIR/NN.txt (file:line: [terms] text, grouped by part), DIR/summary.tsv (hits per part) and FILE, the page sizes
(lesson, kind, words in lesson.md, fixits, renders files, .sh, @image pictures, @figure figures, shadertool on the page,
shadertool in renders scripts). Defaults: DIR = work/scratch/linux-lines, FILE = DIR/page-sizes.tsv. Read-only on both trees.
This machine's marks (WIN-BRIEF): Mesa 25.2.8, llvmpipe (LLVM 21.1.7, 256 bits), glslangValidator 16.4.0, layer 1.4.357."""
import os, re, sys, tempfile
from pathlib import Path
from frgpaths import COURSE_DIR, REF_DIR, SCRATCH_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE / 'endcheck'))
from wintools import Lock
from endcheck import as_text
# term name -> regex. Exclusions are inside each regex (lookarounds) or in SKIP below, each with the false hit it stops
# (found by the Lessons 01-40 control scan, 6 December).
TERMS = {
    # not x86_64-linux-gnu: Lesson 20's clang target, run on Windows; not pre-style4/renders-linux/, a maintainer folder
    'Linux': r'(?<!renders-)(?i:\blinux\b)(?!-gnu)',
    'Ubuntu': r'(?i:ubuntu)',
    'g++': r'(?<![\w+])g\+\+',
    'gcc': r'\b(?:gcc|GCC|GNU)\b',
    'clang': r'(?i:\bclang\b)(?!\+\+ 22| version 22)',   # clang++ 22.1 runs here; in renders only CLANG_LINUX counts
    'bash': r'\bbash\b|#!/bin/(?:ba)?sh|(?<![\w.:/\\-])/bin/',   # not Git for Windows' '/git/bin/' (bat_env)
    '.sh': r'(?<!\benv)\.sh\b',                      # not maintainer/env.sh, this machine's Git Bash set-up
    './': r'(?<![.\w/\\])\./(?=\w)',                 # ./TestEngine.sh, ./a.out; not ../answer
    '/tmp': r'(?<![\w.:/\\-])/tmp\b',                # not C:/tmp (a maintainer path, prescan's business)
    '/home': r'(?<![\w.:/\\-])/home\b',
    '/opt': r'(?<![\w.:/\\-])/opt\b',
    '/usr': r'(?<![\w.:/\\-])/usr\b',
    '/proc,/dev': r'(?<![\w.:/\\-])/(?:proc|dev|etc)/',
    'apt': r'\bapt(?:-get)?\s+(?:install|update|search|show)\b|\bsudo\b',
    '.so': r'\blib[\w+-]*\.so\b',
    # VK_EXT_headless_surface (no display) is Linux's; a "headless render" and shadertool's --headless run here
    'headless': r'headless[_ ]surface|\bno display\b',
    '1.3.275': r'\b1\.3\.275\b',
    # g++ spells size_t and VkDeviceSize "unsigned long" in the signatures it prints; cl says "unsigned __int64"
    'unsigned long': r'[(,]\s*unsigned long\s*[,)&*]|[\'"]unsigned long[\'"]',
    '-l lib': r'(?<![\w-])-l(?:vulkan|shaderc\w*|glfw\w*|pthread|dl|X11|xcb|wayland\w*)\b',
    'gnu flag': r'(?<![\w-])-(?:std=c\+\+\d+|fsanitize\b|W(?:all|extra|pedantic|error)\b|pthread\b|fno-\w+)',
    'LD_': r'\bLD_[A-Z_]+',
    'mktemp': r'\bmktemp\b',
    '$(': r'\$\(',
    'shell': r'(?<!\|)\|(?!\|)\s*(?:grep|sed|awk|head|tail|sort|wc|tee|xargs|cut)\b|\b(?:chmod|nproc|uname)\b|/dev/null|\bexport [A-Z_]+='
             r'|\brm -rf\b|\bls -la?\b',
    '~/': r'(?<![\w~])~/',
    '/mnt': r'(?<![\w.:/\\-])/mnt\b',
    'file:///': r'file:///(?![A-Za-z]:)',            # a Unix path; file:///C:/... is this machine's
    'linux tool': r'\b(?:valgrind|ldd|strace)\b',
    # POSIX code (winport/README.md: the course's child processes are Windows' own); not the CRT's own sys/ headers
    # (05's compilers.py: <sys/stat.h> beside <io.h>)
    'posix': r'#\s*include\s*<(?:unistd|sys/(?!(?:stat|types|timeb|utime|locking)\.h)\w+|dlfcn|pthread|execinfo)\.h>'
             r'|\b(?:fork|waitpid|alarm|sigaction|popen)\s*\(',
    # Linux's crash wording; not doctest's names, "SIGSEGV - Segmentation violation signal", which it prints for an
    # access violation on Windows too (16, 32, 36); not the argument of a signal( call: std::signal(SIGSEGV, h) is
    # Windows' own CRT, the port winport/README.md proposes for 72's nullcb.cpp
    'signal': r'killed by signal|(?<!signal\()(?<!signal\( )\bSIG(?:SEGV|ABRT|ALRM|FPE)\b(?! - )|exit code 139',
    'ld/gcc output': r'undefined reference to|\bcollect2\b|\bld returned\b|\.(?:cpp|hpp|h|cc):\d+:\d+: (?:error|warning|note):'
                     r'|Segmentation fault|core dumped|std::__cxx11|libstdc\+\+|\bglibc\b|\b_ZN\w+',
    'Linux marks': r'LLVM (?!21\.1\.7\b)\d+\.\d+|\bMesa (?!25\.2\.8\b)\d+\.\d+|\b15\.1\.0\b|Glslang Version: \d+:(?!16\.4\.0)'
                   r'|\b(?:13\.3\.0|18\.1\.3)\b|two cores',
}
RX = {k: re.compile(v) for k, v in TERMS.items()}
CLANG_LINUX = re.compile(r'(?i:clang)(?:\+\+)?:? (?:version )?1[0-9]\.')   # Clang 18.1 was Linux's; 22.1 is this machine's
# term -> a line that matches is not a hit for that term
SKIP = {
    '1.3.275': re.compile(r'ApiVersion|\{1, 3, 275\}|1\.3\.0|above 1\.3\b|by numbers|still 1\.3\.275|equivalent|275\'s fields'),  # 05/06's example version
    '/usr': re.compile(r'^#!/usr/bin/env python'),   # a .py's first line, harmless on Windows
}
JUNCTION = re.compile(r'(?!)')   # the junctions of 3 December are gone (19 December 2026): nothing is exempt now
ALL_SKIP = re.compile(r'!In\(Page, "Linux"\)|//.*\bno Linux\b')   # a traces.cpp check that the page has NO Linux word
CODE = {'.cpp', '.hpp', '.h', '.py'}
PARTS = ['page', 'fixits', 'renders', 'answer', 'specs']


BINARY = {'.png', '.bin', '.jpg', '.jpeg', '.bmp', '.tga', '.spv', '.o', '.obj', '.exe', '.dll', '.lib', '.pdb', '.pyc'}


def text(p, notes=None):
    """p's text, or None for a binary or unreadable file; (p, how) goes to notes when p is not plain UTF-8."""
    def note(how):
        if notes is not None: notes.append((p, how))
    try: d = p.read_bytes()
    except OSError as e: note(f'not read: {e.strerror}'); return None
    t = as_text(d)              # endcheck's reader, so this scan and the end check read a file alike (AUDIT-TOOLS 6)
    if t is None:
        if p.suffix.lower() not in BINARY: note('NUL bytes, no BOM: binary, not read')
    elif d[:2] in (b'\xff\xfe', b'\xfe\xff'): note('UTF-16 (BOM)')
    else:
        try: d.decode('utf-8')
        except UnicodeDecodeError:
            try: d.decode('cp1252'); note('not UTF-8: read as cp1252')
            except UnicodeDecodeError: note('neither UTF-8 nor cp1252: read as cp1252 with replacement characters')
    return t.removeprefix('﻿') if t else t      # a UTF-8 BOM is no part of line 1


def files_under(d):
    return sorted(f for f in d.rglob('*') if f.is_file() and '__pycache__' not in f.parts) if d.is_dir() else []


def parts(n, B, C):
    L = B / 'lessons' / n
    md = L / 'lesson.md'
    specs = set(C.glob(f'shader-specs/lesson{n}.spec')) | set(C.glob(f'shader-specs/lesson{n}-*.spec'))
    if md.exists():
        specs |= {C / 'shader-specs' / s for s in re.findall(r'shader-specs/([\w.-]+\.spec)\b', text(md) or '')}
    return {
        'page': [md] if md.exists() else [],
        'fixits': sorted(B.glob(f'fixits/{n}[a-z]/page.md')) + [f for d in sorted(C.glob(f'originals/fixit/{n}[a-z]-*')) for f in files_under(d)],
        'renders': files_under(L / 'renders'),
        'answer': files_under(L / 'answer'),
        'specs': sorted(s for s in specs if s.exists()),
    }


def scan_line(line, part='page', suffix='.md'):
    if ALL_SKIP.search(line): return []
    terms = [k for k, r in RX.items() if r.search(line) and not (k in SKIP and SKIP[k].search(line))]
    if part == 'renders' and 'clang' in terms and not CLANG_LINUX.search(line):
        # the renders' clang++ lines of 01-40 are clang++ 22.1 runs made here (01, 05, 17, 20), with its GNU-style flags
        terms = [k for k in terms if k not in ('clang', 'gnu flag')]
    if suffix in CODE:          # code that runs here (no exemption since the junctions went)
        for k in ('/tmp', '/home'):
            if k in terms and not RX[k].search(JUNCTION.sub('', line)): terms.remove(k)
        if 'headless' in terms: terms.remove('headless')   # code asking for the extension is no claim (15, 36a, 37)
    return terms


def scan(n, B, C):
    """{part: [(file, line no, terms, text)], 'unread': [(file, how)]}; a .sh file gives one entry with line no 0."""
    out = {'unread': []}
    for part, fs in parts(n, B, C).items():
        hits = out.setdefault(part, [])
        for f in fs:
            t = text(f, out['unread'])
            if t is None: continue
            if f.suffix == '.sh':
                hits.append((f, 0, ['.sh'], f'shell script, {len(t.splitlines())} lines: convert the whole file'))
                continue
            for i, line in enumerate(t.splitlines(), 1):
                terms = scan_line(line, part, f.suffix)
                if terms: hits.append((f, i, terms, line.strip()))
    return out


def unshipped(f, B):
    """True for a renders file the learner never gets (ship_renders.py: NEVER_SHIP, SKIP_SUFFIX, renders/.noship)."""
    try: r = f.relative_to(B / 'lessons')
    except ValueError: return False
    if len(r.parts) < 3 or r.parts[1] != 'renders': return False
    if f.name in ('traces.cpp', 'variants.py', 'traces.out') or f.suffix in ('.err', '.o'): return True
    ns = B / 'lessons' / r.parts[0] / 'renders/.noship'
    return ns.exists() and Path(*r.parts[2:]).as_posix() in {l.strip() for l in text(ns).splitlines()}


def sizes(n, B, C):
    L = B / 'lessons' / n; md = text(L / 'lesson.md') or ''
    kind = (re.search(r'^kind:\s*(\S+)', md, re.M) or [None, '?'])[1]
    ren = files_under(L / 'renders')
    pics = sum(len(m.split(',')) for m in re.findall(r'^\s*@image\s+(\S+)', md, re.M))
    sh_tool = any('shadertool' in (text(f) or '') for f in ren if f.suffix in ('.sh', '.py', '.bat', '.cpp'))
    return [n, kind, len(md.split()), len(list(B.glob(f'fixits/{n}[a-z]/page.md'))), len(ren),
            sum(f.suffix == '.sh' for f in ren), pics, len(re.findall(r'^\s*@figure\b', md, re.M)),
            'yes' if 'shadertool' in md.lower() else 'no', 'yes' if sh_tool else 'no']


def lessons(args):
    out = []
    for a in args:
        lo, _, hi = a.partition('-')
        out += [f'{k:02d}' for k in range(int(lo), int(hi or lo) + 1)]
    return out


def rel(f, B, C):
    for root, name in ((B, 'bundle'), (C, 'course')):
        try: return f'{name}:' + f.relative_to(root).as_posix()
        except ValueError: pass
    return f.as_posix()


def merge(path, rows, named):
    """Writes rows (a header, then one row per lesson) to path, keeping path's rows of lessons not named in this run
    (a run for 08 25 26 left the other 151 rows of summary.tsv and page-sizes.tsv out: P40, 6 December)."""
    with Lock(str(path) + '.lock'):     # two runs with the default outputs at once each keep the other's rows (AUDIT-TOOLS 17)
        old = path.read_text(encoding='utf-8').splitlines() if path.exists() else []
        keep = [l for l in old[1:] if l and l.split('\t')[0] not in named] if old[:1] == rows[:1] else []
        body = sorted(keep + rows[1:], key=lambda l: int(l.split('\t')[0]))
        path.write_text('\n'.join(rows[:1] + body) + '\n', encoding='utf-8')


def run(ns, B, C, out, sizes_file):
    out.mkdir(parents=True, exist_ok=True)
    summary = ['lesson\t' + '\t'.join(PARTS) + '\ttotal']
    for n in ns:
        if not (B / 'lessons' / n / 'lesson.md').exists(): continue
        res = scan(n, B, C)
        counts = [len(res[p]) for p in PARTS]
        lines = [f'# Lesson {n}: {sum(counts)} hits (' + ', '.join(f'{p} {c}' for p, c in zip(PARTS, counts)) + ')',
                 '# bundle: = ' + B.as_posix() + ', course: = ' + C.as_posix() + '; a .sh file is one hit']
        for p in PARTS:
            lines.append(f'\n## {p}: {len(res[p])}')
            lines += [f'{rel(f, B, C)}:{i}:{" (not shipped)" if unshipped(f, B) else ""} [{", ".join(t)}] {s[:240]}'
                      for f, i, t, s in res[p]]
        if res['unread']:
            lines.append(f'\n## not plain UTF-8, or not read: {len(res["unread"])}')
            lines += [f'{rel(f, B, C)}: {how}' for f, how in res['unread']]
        for f, how in res['unread']: print(f'{n} {rel(f, B, C)}: {how}')
        (out / f'{n}.txt').write_text('\n'.join(lines) + '\n', encoding='utf-8')
        summary.append(n + '\t' + '\t'.join(map(str, counts)) + f'\t{sum(counts)}')
    merge(out / 'summary.tsv', summary, set(ns))
    if sizes_file:
        rows = ['lesson\tkind\twords in lesson.md\tfixits\trenders files\t.sh\tpictures (@image)\tfigures (@figure)'
                '\tshadertool on page\tshadertool in renders']
        rows += ['\t'.join(map(str, sizes(n, B, C))) for n in ns if (B / 'lessons' / n / 'lesson.md').exists()]
        merge(Path(sizes_file), rows, set(ns))
    return summary


def selftest():
    """Plants Linux lines and look-alikes in a scratch bundle/course; asserts exactly the planted lines are found."""
    plant = {  # line -> expected terms ([] = must NOT hit: a false positive seen in Lessons 01-40 or 41+)
        'Run ./TestEngine.sh 41 first.': ['.sh', './'],
        'g++ -std=c++20 -O2 main.cpp -lvulkan': ['g++', '-l lib', 'gnu flag'],
        'GPU: llvmpipe (LLVM 20.1.2, 256 bits)': ['Linux marks'],
        'GPU: llvmpipe (LLVM 21.1.7, 256 bits)': [],
        'driverInfo = Mesa 25.2.8-0ubuntu0.24.04.4': ['Ubuntu'],
        'Mesa 25.2.8': [],
        'out=$(mktemp -d)': ['mktemp', '$('],
        'export LD_LIBRARY_PATH=/opt/vulkan14/lib': ['/opt', 'LD_', 'shell'],
        'loads libvulkan.so.1 from /usr/lib': ['/usr', '.so'],
        'std::vector<unsigned long> f(unsigned long)': ['unsigned long'],
        'unsigned long long x;': [],
        'see ../answer/Image.cpp': [],
        'VK_BUILD_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR': [],
        'shadertool.bat --file yours.frag --headless --size 512 256': [],
        'This machine has no VK_EXT_headless_surface.': ['headless'],   # listed: the writer says it plainly or drops it
        'The framework runs --headless_surface here.': ['headless'],
        'copy from reference/lessons': [],
        'main.cpp:12:5: error: no match for call': ['ld/gcc output'],
        'clang++ 22.1 refuses it': [],
        'clang version 18.1.3': ['clang', 'Linux marks'],
        'an apt name for it': [],
        'the layer 1.3.275 said': ['1.3.275'],
        'vulkaninfo | grep deviceName': ['shell'],
        'its last parameter, "unsigned long" on': ['unsigned long'],
        "LIBS = ['-lshaderc']": ['-l lib'],
        'if (cut == npos || cut == 0u) cut = 1;': [],   # 41+ scan: C++ "||" is no pipe
        'This machine has no display.': ['headless'],
        'Built on Linux.': ['Linux'],
        'on linux the loader': ['Linux'],
        '#include <sys/wait.h>': ['posix'],
        'pid_t p = fork();': ['posix'],
        'waitpid(p, &s, 0); alarm(10);': ['posix'],
        'the process was killed by signal 11': ['signal'],
        'it ended with SIGSEGV': ['signal'],
        'run it under valgrind': ['linux tool'],
        'ldd app': ['linux tool'],
        'strace -f app': ['linux tool'],
        'cp ~/frg/x .': ['~/'],
        'rm -rf build': ['shell'],
        'ls -la renders': ['shell'],
        'mount /mnt/c': ['/mnt'],
        'open file:///home/you/x.html': ['file:///'],
        'open file:///C:/tmp/x.html': [],
        'FILE* f = _popen("dir", "r");': [],
        'Image::~Image() = default;': [],
        # the control scan's false hits (Lessons 01-40), each must stay silent
        '#!/usr/bin/env python3': [],
        "for s in ('/git/usr/', '/git/mingw64/', '/git/bin/')": [],
        'python3 x.py   (Git Bash with maintainer/env.sh sourced)': [],
        'ApiVersion v{1, 3, 275};   // v: 1.3.275, its word 0x00403113': [],
        'CHECK(!In(Page, "Linux") && !std::regex_search(Page, std::regex("\\\\.sh\\\\b")) && !In(Page, "./shadertool"));': [],
        '// Windows only: no Linux command or word left on the page': [],
        'static_cast<unsigned long>(code)': [],
        'each sample is one pixel of a small headless render': [],
        '#include <sys/stat.h>': [],                                               # 05's compilers.py, with <io.h>
        'kept in work/backups/renders-linux/07."""': [],                   # 07, 08, 09 docstrings
        'got: SIGSEGV - Segmentation violation signal': [],                       # doctest, run here (16, 32, 36)
        'std::signal(SIGSEGV, OnSegv);': [],                                      # the CRT's signal(): a Windows port
        'signal( SIGABRT, h);': [],
        'sigaction(SIGSEGV, &crash, nullptr);': ['posix', 'signal'],              # POSIX's own: still both
    }
    tmp = tempfile.TemporaryDirectory(prefix='linuxlines-', dir=os.environ.get('LINUXLINES_TMP'))   # its own, fresh each run
    assert scan_line('clang --target=x86_64-linux-gnu -c l.s', 'renders', '.cpp') == []   # Lesson 20, run here
    assert scan_line('clang --target=x86_64-linux-gnu -c l.s', 'page', '.md') == ['clang']  # a cl-only course's page
    assert scan_line("cmd = ['clang++', '-std=c++20', '-Wall', 'main.cpp']", 'renders', '.py') == []   # 01's clang++ 22.1
    assert scan_line("g++ -std=c++20 -Wall main.cpp", 'renders', '.out') == ['g++', 'gnu flag']
    assert scan_line('AddRequiredExtension("VK_EXT_headless_surface");', 'answer', '.cpp') == []
    assert scan_line('The apps ran with --headless_surface.', 'renders', '.out') == ['headless']
    assert scan_line('clang++: clang version 22.1.0', 'renders', '.out') == []
    assert scan_line('const std::string L = FRGP_REPO "/reference/lessons/07/";', 'renders', '.cpp') == []   # repo path, code
    assert scan_line('const std::string L = "/tmp/lessons/07/";', 'page', '.md') == ['/tmp']    # a claim on a page
    assert scan_line(f'cp {REF_DIR}/x /tmp/y', 'renders', '.py') == ['/tmp']                          # a real /tmp beside it
    with tmp as root:
        root = Path(root)
        B, C = root / 'bundle', root / 'course'
        body = '\n'.join(plant)
        for p, t in {B / 'lessons/77/lesson.md': 'kind: Shader\n@image a.png,b.png cap\n@figure x\nshadertool.bat ...\n'
                     'shader-specs/extra.spec\n' + body,
                     B / 'fixits/77a/page.md': body, C / 'originals/fixit/77a-x/fixit.txt': body,
                     B / 'lessons/77/renders/make.out': body, B / 'lessons/77/renders/sub/v.out': body,
                     B / 'lessons/77/renders/make.sh': 'echo hi\necho there\n',
                     B / 'lessons/77/renders/__pycache__/x.pyc': body,
                     B / 'lessons/77/answer/NOTES.txt': body, C / 'shader-specs/lesson77.spec': body,
                     C / 'shader-specs/lesson77-x.spec': body, C / 'shader-specs/lesson770.spec': body,
                     C / 'shader-specs/extra.spec': body, C / 'shader-specs/lesson78.spec': body}.items():
            p.parent.mkdir(parents=True, exist_ok=True); p.write_text(t, encoding='utf-8')
        # not UTF-8: PowerShell 5.1's '>' writes UTF-16 with a BOM; an editor may save cp1252
        (B / 'lessons/77/renders/make.out').write_text(body, encoding='utf-16')
        (B / 'lessons/77/renders/sub/v.out').write_text(body + '\ncaf\xe9\n', encoding='cp1252')
        (B / 'lessons/77/renders/pic.png').write_bytes(b'\x89PNG\r\n\x1a\n\0\0\0\rIHDR Linux')   # binary, a known kind
        (B / 'lessons/77/renders/odd.dat').write_bytes(b'Linux\0\0')                            # binary, listed
        (B / 'lessons/77/renders/.noship').write_text('# reads the answer\nsub/v.out\n', encoding='utf-8')
        assert unshipped(B / 'lessons/77/renders/sub/v.out', B) and not unshipped(B / 'lessons/77/renders/make.out', B)
        res = scan('77', B, C)
        assert sorted((f.name, how) for f, how in res['unread']) == [
            ('make.out', 'UTF-16 (BOM)'), ('odd.dat', 'NUL bytes, no BOM: binary, not read'),
            ('v.out', 'not UTF-8: read as cp1252')], res['unread']
        want = {s: t for s, t in plant.items() if t}
        for part, nfiles in (('page', 1), ('fixits', 2), ('renders', 2), ('answer', 1), ('specs', 3)):
            got = [(f.name, s, t) for f, i, t, s in res[part] if i]
            for s, t in want.items():
                assert sum(1 for g in got if g[1] == s) == nfiles, (part, s, got)
                for g in got:
                    if g[1] == s: assert g[2] == t, (part, s, g[2], t)
            stray = [g for g in got if g[1] not in want]
            assert not stray, (part, stray)
        assert [(f.name, i) for f, i, t, s in res['renders'] if not i] == [('make.sh', 0)], res['renders']
        assert sizes('77', B, C) == ['77', 'Shader', sizes('77', B, C)[2], 1, 6, 1, 2, 1, 'yes', 'no'], sizes('77', B, C)
        # a run for some lessons keeps the other lessons' rows of both tables, and puts its own in, in lesson order
        out, sz = root / 'out', root / 'sizes.tsv'
        run(['77'], B, C, out, sz)
        fresh = {f: f.read_text(encoding='utf-8').splitlines() for f in (out / 'summary.tsv', sz)}
        for f, (head, row) in fresh.items():
            f.write_text(f'{head}\n120\tother\n77\tstale\n05\tother\n', encoding='utf-8')
        run(['77'], B, C, out, sz)
        for f, (head, row) in fresh.items():
            assert f.read_text(encoding='utf-8').splitlines() == [head, '05\tother', row, '120\tother'], f.read_text()
        print(f'selftest ok: {len(want)} planted lines found in 5 parts, {len(plant) - len(want)} look-alikes not')


if __name__ == '__main__':
    a = sys.argv[1:]
    if a == ['--selftest']: selftest(); sys.exit(0)
    opt = {'--bundle': REF_DIR, '--course': COURSE_DIR, '--out': f'{SCRATCH_DIR}/linux-lines',
           '--sizes': f'{SCRATCH_DIR}/linux-lines/page-sizes.tsv'}
    while a and a[0] in opt: opt[a[0]] = a[1]; a = a[2:]
    if not a: sys.exit(__doc__)
    for row in run(lessons(a), Path(opt['--bundle']), Path(opt['--course']), Path(opt['--out']), opt['--sizes']):
        print(row)
