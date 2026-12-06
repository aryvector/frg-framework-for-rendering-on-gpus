"""Lesson 01's mutations: each one change to the answer's UniqueHandle code; Test01UniqueHandle.cpp, or the compiler,
must catch every one.
    python3 mutations.py <your course folder> > mutations.out      (Git Bash or cmd; TestEngine.bat finds cl)
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), as TestEngine.bat builds: cl, /W3.
Lesson 01 is a header template, so there is no Lesson 01 section in refimpl.cpp (and fastref does not apply): each
mutation edits the header as the learner finishes it, the shipped header with the answer's code (every //@@ step block of
answer/include/Core/UniqueHandle.hpp) placed below its marker, and runs TestEngine.bat 1 in a copy of the course's frg/,
as the learner runs it from a Windows prompt (Git's Unix tools off PATH). TestEngine.bat builds every file again on
each run. A search string must occur exactly once in that whole header (asserted before anything runs), so a mutation may change a
declaration as well as a definition.
Verdicts: CAUGHT (a test fails), MISSED (every test passes). A mutation named "(does not compile)" is a definition the
compiler must refuse: CAUGHT when the build fails, and its first error line is printed in place of the failed tests. Any
other mutation that does not build is BROKEN (the mutation itself is wrong). A mutation named "(passes)" is one the page
says no test sees: it prints MISSED. The one named "(correct)" is a correct alternative (move assignment through a
temporary and Swap): ALLOWED when it passes, REFUSED when a test fails.
ONLY='name|name' runs only those (a name that matches none runs only "unchanged")."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path
C = Path(sys.argv[1]); HERE = Path(__file__).resolve().parent
ANS = (HERE.parent / 'answer' / 'include' / 'Core' / 'UniqueHandle.hpp').read_text()
CODE = ''.join(b for n, b in re.findall(r'//@@ step (\d+)\n(.*?)//@@ end\n', ANS, re.S))
STUB = (C / 'frg' / 'include' / 'Core' / 'UniqueHandle.hpp').read_text()
MARK = '// YOUR IMPLEMENTATION GOES HERE.\n'
assert STUB.count(MARK) == 1
FULL = STUB.replace(MARK, MARK + '\n' + CODE)
T = 'template <typename HandleT, typename DeleterT>\n'
ASSIGN_BODY = ('    if (this != &other)\n    {\n        if (handle_ != HandleT{})\n            deleter_(handle_);\n'
               '        handle_       = other.handle_;\n        deleter_      = std::move(other.deleter_);\n'
               '        other.handle_ = HandleT{};\n    }\n')
M = [
    # Step 5: the owning constructor and the destructor
    ('ctor: handle not kept', '    : handle_{handle}, deleter_{deleter}', '    : handle_{}, deleter_{deleter}'),
    ('ctor: deleter not kept', '    : handle_{handle}, deleter_{deleter}', '    : handle_{handle}, deleter_{}'),
    ('ctor: destroys at once', '    : handle_{handle}, deleter_{deleter}\n{\n}',
     '    : handle_{handle}, deleter_{deleter}\n{\n    deleter_(handle_);\n}'),
    ('destructor: never destroys', '~UniqueHandle() noexcept\n{\n    if (handle_ != HandleT{})\n        deleter_(handle_);\n}',
     '~UniqueHandle() noexcept\n{\n}'),
    ('destructor: no check', '~UniqueHandle() noexcept\n{\n    if (handle_ != HandleT{})\n        deleter_(handle_);',
     '~UniqueHandle() noexcept\n{\n    deleter_(handle_);'),
    ('ctor: explicit repeated (does not compile)', T + 'UniqueHandle<HandleT, DeleterT>::UniqueHandle(HandleT handle',
     T + 'explicit UniqueHandle<HandleT, DeleterT>::UniqueHandle(HandleT handle'),
    ('destructor: noexcept left out (does not compile)', 'UniqueHandle<HandleT, DeleterT>::~UniqueHandle() noexcept',
     'UniqueHandle<HandleT, DeleterT>::~UniqueHandle()'),
    # Step 6: Get and operator bool
    ('get: returns the empty value', '    return handle_;\n}\n', '    return HandleT{};\n}\n'),
    ('bool: always true', '    return handle_ != HandleT{};\n}\n', '    return true;\n}\n'),
    ('bool: always false (passes)', '    return handle_ != HandleT{};\n}\n', '    return false;\n}\n'),
    ('bool: return type written (does not compile)', T + 'UniqueHandle<HandleT, DeleterT>::operator bool',
     T + 'bool UniqueHandle<HandleT, DeleterT>::operator bool'),
    ('get: const left out (does not compile)', '::Get() const noexcept\n{', '::Get() noexcept\n{'),
    # Step 7: Release
    ('release: not emptied', '    HandleT released = handle_;\n    handle_ = HandleT{};', '    HandleT released = handle_;'),
    ('release: emptied before the copy', '    HandleT released = handle_;\n    handle_ = HandleT{};',
     '    handle_ = HandleT{};\n    HandleT released = handle_;'),
    ('release: destroys as well', '    HandleT released = handle_;\n    handle_ = HandleT{};',
     '    HandleT released = handle_;\n    deleter_(handle_);\n    handle_ = HandleT{};'),
    ('release: noexcept left out (does not compile)', '::Release() noexcept', '::Release()'),
    # Step 9: the move constructor
    ('move ctor: source kept', '    : handle_{other.handle_}, deleter_{std::move(other.deleter_)}\n{\n    other.handle_ = HandleT{};\n}',
     '    : handle_{other.handle_}, deleter_{std::move(other.deleter_)}\n{\n}'),
    ('move ctor: deleter not taken', '    : handle_{other.handle_}, deleter_{std::move(other.deleter_)}',
     '    : handle_{other.handle_}, deleter_{}'),
    ('move ctor: deleter copied (passes)', '    : handle_{other.handle_}, deleter_{std::move(other.deleter_)}',
     '    : handle_{other.handle_}, deleter_{other.deleter_}'),
    ('move ctor: noexcept left out (does not compile)', '::UniqueHandle(UniqueHandle&& other) noexcept\n',
     '::UniqueHandle(UniqueHandle&& other)\n'),
    ('move ctor: noexcept off the declaration too (does not compile)', '    UniqueHandle(UniqueHandle&& other) noexcept;',
     '    UniqueHandle(UniqueHandle&& other);', '::UniqueHandle(UniqueHandle&& other) noexcept\n',
     '::UniqueHandle(UniqueHandle&& other)\n'),
    # Step 10: move assignment
    ('assign: no self check', '    if (this != &other)\n    {\n        if (handle_', '    {\n        if (handle_'),
    ('assign: old handle leaked', '        if (handle_ != HandleT{})\n            deleter_(handle_);\n        handle_       = other.handle_;',
     '        handle_       = other.handle_;'),
    ('assign: destroys the adopted handle', '        if (handle_ != HandleT{})\n            deleter_(handle_);\n        handle_       = other.handle_;\n',
     '        handle_       = other.handle_;\n        if (handle_ != HandleT{})\n            deleter_(handle_);\n'),
    ('assign: source kept', '        deleter_      = std::move(other.deleter_);\n        other.handle_ = HandleT{};\n',
     '        deleter_      = std::move(other.deleter_);\n'),
    ('assign: deleter not taken', '        deleter_      = std::move(other.deleter_);\n', ''),
    ('assign: Swap with other only', ASSIGN_BODY, '    Swap(other);\n'),
    ('assign: return type short (does not compile)', T + 'UniqueHandle<HandleT, DeleterT>& UniqueHandle<HandleT, DeleterT>::operator=',
     T + 'UniqueHandle& UniqueHandle<HandleT, DeleterT>::operator='),
    # Step 11: Reset
    ('reset: no same-handle check', '    if (handle == handle_)\n        return;\n', ''),
    ('reset: destroys the new handle', '    if (handle_ != HandleT{})\n        deleter_(handle_);\n    handle_ = handle;',
     '    HandleT old = handle_;\n    handle_ = handle;\n    if (old != HandleT{})\n        deleter_(handle_);'),
    ('reset: no argument does nothing', '    if (handle == handle_)\n        return;', '    if (handle == handle_ || handle == HandleT{})\n        return;'),
    ('reset: no argument leaks', '    if (handle_ != HandleT{})\n        deleter_(handle_);\n    handle_ = handle;',
     '    if (handle_ != HandleT{} && handle != HandleT{})\n        deleter_(handle_);\n    handle_ = handle;'),
    ('reset: default argument repeated (does not compile)', '::Reset(HandleT handle) noexcept', '::Reset(HandleT handle = HandleT{}) noexcept'),
    # Step 12: Swap
    ('swap: handles only', '    std::swap(deleter_, other.deleter_);\n', ''),
    ('swap: destroys first', '    std::swap(handle_, other.handle_);\n', '    std::swap(handle_, other.handle_);\n    Reset();\n'),
    ('swap: noexcept left out (does not compile)', '::Swap(UniqueHandle& other) noexcept', '::Swap(UniqueHandle& other)'),
    ('assign: temporary and Swap (correct)', ASSIGN_BODY, '    UniqueHandle tmp{std::move(other)};\n    Swap(tmp);\n'),
]
def pairs(m):
    return list(zip(m[1::2], m[2::2]))
def mutate(m):
    text = FULL
    for a, b in pairs(m): text = text.replace(a, b)
    return text
for m in M:
    for a, b in pairs(m): assert FULL.count(a) == 1, (m[0], FULL.count(a), a)
W = Path(tempfile.mkdtemp())
shutil.copytree(C / 'frg', W / 'frg', ignore=shutil.ignore_patterns('build'))
for d in ('lessons', 'apps', 'progress'): (W / d).mkdir()
shutil.copytree(C / 'tools' / 'course', W / 'tools' / 'course')
for f in (C / 'lessons').glob('*.html'): (W / 'lessons' / f.name).touch()
for f in (W / 'frg' / 'src').rglob('*.cpp'): f.unlink()
# As from a Windows prompt: Git's Unix folders off PATH, or `find` and `sort` in the .bat resolve to the Unix tools.
UNIX = ('/git/usr/', '/git/mingw64/')
PATH = [p for p in os.environ['PATH'].split(os.pathsep)
        if not any(u in p.lower().replace('\\', '/') + '/' for u in UNIX) and not p.lower().replace('\\', '/').rstrip('/').endswith('/git/bin')]
env = {**os.environ, 'PATH': os.pathsep.join(PATH), 'FRG_NO_RECORD': '1'}
def run(text):
    (W / 'frg' / 'include' / 'Core' / 'UniqueHandle.hpp').write_text(text)
    r = subprocess.run(['cmd', '/c', str(W / 'frg' / 'TestEngine.bat'), '1'], cwd=W / 'frg', capture_output=True, text=True,
                       errors='replace', env=env)
    lines = r.stdout.splitlines()
    passing = next((l.strip() for l in lines if re.match(r'^\s+\d+ of \d+ passing', l)), 'BUILD FAILED')
    errors = [m.group(0) for l in lines for m in [re.search(r'(?:fatal )?error C\d+: .*', l)] if m]
    return passing, [l.strip() for l in lines if l.startswith('  FAILED')], errors[:1]
p, f, e = run(FULL)
print(f'{"unchanged":52s} {p.split(".")[0]}  {f or e}')
ONLY = os.environ.get('ONLY', '')
for m in M:
    name = m[0]
    if ONLY and name not in ONLY.split('|'): continue
    p, f, e = run(mutate(m))
    if name.endswith('(does not compile)'):
        verdict, f = ('CAUGHT', e) if p == 'BUILD FAILED' else ('MISSED', f)
    elif p == 'BUILD FAILED':
        verdict, f = 'BROKEN', e
    elif name.endswith('(correct)'):
        verdict = 'ALLOWED' if not f else 'REFUSED'
    else:
        verdict = 'CAUGHT' if f else 'MISSED'
    print(f'{name:52s} {verdict} {p.split(".")[0]}  {f}', flush=True)
shutil.rmtree(W)
