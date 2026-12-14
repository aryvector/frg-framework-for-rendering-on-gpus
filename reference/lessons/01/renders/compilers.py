"""Lesson 01's compiler and library measurements, on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools, cl):
what cl says to each definition the page says it refuses or accepts, the [[nodiscard]] warning, explicit operator bool,
the Going deeper numbers, and the compiler facts the fixits 01a-01c state (vector growth, self-move, a silent warning).
    python3 compilers.py C:/home/you/gpud-course > compilers.out      (from a shell where cl runs: env.sh or a
                                                                          Developer Command Prompt)
The header is the shipped one with the answer's code below its marker (as mutations.py builds it); each case changes
one search string (asserted to occur once) and compiles a small file with cl and TestEngine.bat's flags (/W3); a few
cases also at /W4, or with one warning turned on (/w15267: C5267 at level 1), or with clang++ (22.1, run inside the
MSVC environment: cl's headers and library), where a page compares them. A case prints the first error or warning line, or "no diagnostic"; a case that runs prints the
program's output too. No Vulkan and no GPU: plain C++. Linux (g++, clang++ there) is no longer tested."""
import re, subprocess, sys, tempfile
from pathlib import Path
C = Path(sys.argv[1]); HERE = Path(__file__).resolve().parent
ANS = (HERE.parent / 'answer' / 'include' / 'Core' / 'UniqueHandle.hpp').read_text()
CODE = ''.join(b for n, b in re.findall(r'//@@ step (\d+)\n(.*?)//@@ end\n', ANS, re.S))
STUB = (C / 'frg' / 'include' / 'Core' / 'UniqueHandle.hpp').read_text()
MARK = '// YOUR IMPLEMENTATION GOES HERE.\n'
assert STUB.count(MARK) == 1
FULL = STUB.replace(MARK, MARK + '\n' + CODE)
W = Path(tempfile.mkdtemp()); (W / 'Core').mkdir()
# TestEngine.bat's cl flags (/Zi left out: nothing here is debugged)
CL = ['cl', '/nologo', '/std:c++20', '/EHsc', '/W3', '/bigobj', '/D_CRT_SECURE_NO_WARNINGS', '/wd5046',
      '/external:I', str(C / 'frg' / 'third_party'), '/external:W0']
D = 'struct D { void operator()(int) const noexcept {} };\n'
INST = '#include <Core/UniqueHandle.hpp>\n' + D + 'template class FRG::Core::UniqueHandle<int, D>;\nint main() {}\n'
USE = '#include <Core/UniqueHandle.hpp>\n#include <cstdio>\n' + D + 'using H = FRG::Core::UniqueHandle<int, D>;\n'

def first(text, files):
    # the first error or warning in a file this script wrote: cl may also print notes and lines from the library
    for line in text.splitlines():
        if not any(f in line for f in files): continue
        m = re.search(r'\b((?:fatal )?error|warning) (C\d+): (.*)', line)
        if m: return f'{m.group(1)} {m.group(2)}: {m.group(3)}'
        m = re.search(r'\b(error|warning): (.*)', line)
        if m: return f'{m.group(1)}: {m.group(2)}'
    return 'no diagnostic'

def case(name, main, changes=(), run=False, compilers=('cl',), inc=None):
    header = FULL
    for a, b in changes:
        assert header.count(a) == 1, (name, a)
        header = header.replace(a, b)
    (W / 'Core' / 'UniqueHandle.hpp').write_text(header)
    (W / 'main.cpp').write_text(main)
    print(name)
    for cxx in compilers:
        incs = [str(W)] + ([str(inc)] if inc else [])
        if cxx == 'clang++':
            cmd = ['clang++', '-std=c++20', '-Wall', '-Wextra', *sum((['-I', i] for i in incs), []), 'main.cpp']
            cmd += ['-o', 'a.exe'] if run else ['-fsyntax-only']
        else:
            cmd = CL + cxx.split()[1:] + sum((['/I', i] for i in incs), []) + ['main.cpp']   # 'cl /W4': cl, then /W4
            cmd += ['/Fe:a.exe'] if run else ['/c']
        r = subprocess.run(cmd, cwd=W, capture_output=True, text=True, errors='replace')
        out = first(r.stdout + r.stderr, ('main.cpp', 'UniqueHandle.hpp', 'TextureCache.hpp')) + ('' if r.returncode == 0 else '  (refused)')
        if run and r.returncode == 0:
            p = subprocess.run([str(W / 'a.exe')], cwd=W, capture_output=True, text=True)
            out += '; ran: ' + p.stdout.strip().replace('\n', ' / ')
        print(f'  {cxx:8} {out}')

T = 'template <typename HandleT, typename DeleterT>\n'
ver = subprocess.run(['cl'], capture_output=True, text=True)
print('compilers:', (ver.stderr + ver.stdout).strip().splitlines()[0].strip(), '|',
      subprocess.run(['clang++', '--version'], capture_output=True, text=True).stdout.splitlines()[0])
case('the answer as it is', INST)
case('Step 5: destructor definition without noexcept', INST, [('::~UniqueHandle() noexcept', '::~UniqueHandle()')])
case('Step 5: explicit written again on the constructor', INST,
     [(T + 'UniqueHandle<HandleT, DeleterT>::UniqueHandle(HandleT handle', T + 'explicit UniqueHandle<HandleT, DeleterT>::UniqueHandle(HandleT handle')])
case('Step 6: Get without const', INST, [('::Get() const noexcept\n{', '::Get() noexcept\n{')])
case('Step 6: operator bool with a return type', INST,
     [(T + 'UniqueHandle<HandleT, DeleterT>::operator bool', T + 'bool UniqueHandle<HandleT, DeleterT>::operator bool')])
case('Step 6: [[nodiscard]] written again on Get', INST,
     [(T + 'HandleT UniqueHandle<HandleT, DeleterT>::Get()', T + '[[nodiscard]] HandleT UniqueHandle<HandleT, DeleterT>::Get()')])
case('Step 7: Release without noexcept', INST, [('::Release() noexcept', '::Release()')])
case('Step 7: h.Release(); on its own line', USE + 'int main() { H h{5, D{}}; h.Release(); }\n')
case('Step 9: move constructor without noexcept', INST, [('::UniqueHandle(UniqueHandle&& other) noexcept\n', '::UniqueHandle(UniqueHandle&& other)\n')])
case('Step 10: operator= with the bare class name as return type', INST,
     [(T + 'UniqueHandle<HandleT, DeleterT>& UniqueHandle', T + 'UniqueHandle& UniqueHandle')])
case('Step 11: Reset with its default argument written again', INST, [('::Reset(HandleT handle) noexcept', '::Reset(HandleT handle = HandleT{}) noexcept')])
case('Step 12: Swap without noexcept', INST, [('::Swap(UniqueHandle& other) noexcept', '::Swap(UniqueHandle& other)')])
case('Step 4: a .cpp left behind (the header with the bodies, then Get defined again)',
     '#include <Core/UniqueHandle.hpp>\nnamespace FRG::Core {\n' + T + 'HandleT UniqueHandle<HandleT, DeleterT>::Get() const noexcept { return handle_; }\n}\nint main() {}\n')
case('Step 6: explicit operator bool, if (a)', USE + 'int main() { H a{5, D{}}; if (a) std::puts("if (a) compiles and is true"); }\n', run=True)
case('Step 6: explicit operator bool, a == b', USE + 'int main() { H a{5, D{}}, b{6, D{}}; return a == b; }\n')
case('Step 6: explicit operator bool, a + 1', USE + 'int main() { H a{5, D{}}; return a + 1; }\n')
NOEXP = [('[[nodiscard]] explicit operator bool() const noexcept;', '[[nodiscard]] operator bool() const noexcept;')]
case('Going deeper: plain operator bool, a == b and a + 1', USE +
     'int main() { H a{5, D{}}, b{6, D{}}; std::printf("a == b: %d, a + 1: %d\\n", int(a == b), int(a + 1)); }\n', NOEXP,
     run=True, compilers=('cl', 'cl /W4'))
case('Going deeper: sizes', '#include <cstdio>\n#include <functional>\n#include <memory>\n'
     'int main() { std::printf("std::function<void(int)> %zu, std::unique_ptr<int> %zu, int* %zu, void(*)(int) %zu\\n", '
     'sizeof(std::function<void(int)>), sizeof(std::unique_ptr<int>), sizeof(int*), sizeof(void(*)(int))); }\n', run=True)
ONLY_DTOR = ('#include <cstdio>\n#include <utility>\nstruct LogFile { int f; explicit LogFile(int x) : f(x) {} '
             '~LogFile() { if (f) std::puts("close"); } };\n'
             'int main() { LogFile a{1}; LogFile b{std::move(a)}; }\n')
case('Going deeper: a class with only a destructor, moved once', ONLY_DTOR, run=True, compilers=('cl', 'cl /W4', 'cl /w15267'))
case('Step 1: a vector of LogFile growing from room for 1 to room for 2 (emplace_back)',
     '#include <cstdio>\n#include <vector>\nstatic int copies = 0, closes = 0;\n'
     'struct LogFile { int f; explicit LogFile(int x) : f(x) {} LogFile(const LogFile& o) : f(o.f) { ++copies; } '
     '~LogFile() { if (f) ++closes; } };\n'
     'int main() { std::vector<LogFile> logs; logs.reserve(1); logs.emplace_back(1); logs.emplace_back(2); '
     'std::printf("while growing: copies=%d closes=%d\\n", copies, closes); }\n', run=True)
case('Fixit 01a: the capacity of a vector with no reserve after each of six push_backs',
     '#include <cstdio>\n#include <vector>\n'
     'int main() { std::vector<int> v; for (int i = 0; i < 6; ++i) { v.push_back(i); std::printf("%zu ", v.capacity()); } }\n',
     run=True)
case('Fixit 01b: h = std::move(h), written with one name', USE + '#include <utility>\nint main() { H h{7, D{}}; h = std::move(h); }\n',
     compilers=('cl', 'cl /W4', 'clang++'))
F01C = next((C / 'originals' / 'fixit').glob('01c-*'))
case("Fixit 01c: the colleague's TextureCache.hpp and main.cpp, as shipped", (F01C / 'main.cpp').read_text(),
     compilers=('cl', 'cl /W4'), inc=F01C)
