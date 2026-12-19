#!/usr/bin/env python3
"""Lesson 05: the compiler and library claims the page quotes, run here. Writes compilers.out beside this script. It reads
the answer, so .noship keeps it out of the course (CORRECTIONS C6).
    python3 compilers.py course        (Git Bash with win/env.sh sourced, or a Developer prompt)
Machine: Windows 11, MSVC 19.51 (Visual Studio 2026 Build Tools) with TestEngine.bat's flags, clang++ 22.1 inside the
MSVC environment, the Vulkan SDK 1.4.357 (its headers only). No GPU is used.
What it measures, by the page's steps:
  Step 8   the answer's ApiVersion.hpp with one mistake each: the first error of cl and of clang++
  Step 5   a member function after FRG_LOG_CATEGORY, called from outside: cl's error
  Step 11  a switch that names two of an enum's three values, with no default: clang++, cl /W3, /W4, and C4062 turned on
  Step 15  std::to_chars with no precision, as a float and as a double
  Step 13  whether the C runtime buffers standard error: bytes already in the file after fputs("x"), before any flush
  Steps 14 and 18  the answer's three .cpp files built with cl (warnings, errors); then the Windows branches run: a live
           message's time (localtime_s) against GetLocalTime, AssertionFailed with no handler and no debugger, and the
           same under a debugger (a minimal one, written here: CreateProcess with DEBUG_ONLY_THIS_PROCESS)."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path
from frgpaths import SCRATCH_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

C = Path(sys.argv[1]).resolve(); L = Path(__file__).resolve().parent.parent; OUT = Path(__file__).resolve().parent / 'compilers.out'
SDK = os.environ['VULKAN_SDK']
T = Path(tempfile.mkdtemp(prefix='comp05-', dir=SCRATCH_DIR))
# TestEngine.bat's flags (it adds /Zi, which only writes debug information)
FLAGS = ['/nologo', '/std:c++20', '/EHsc', '/W3', '/bigobj', '/D_CRT_SECURE_NO_WARNINGS', '/wd5046',
         '/external:I', str(C / 'frg' / 'third_party'), '/external:W0']
INC = ['/I', str(T / 'inc'), '/I', str(C / 'frg' / 'include'), '/I', SDK + '\\Include']
lines = []
def say(s=''): lines.append(s)
def run(cmd, **kw): return subprocess.run(cmd, cwd=T, capture_output=True, text=True, errors='replace', **kw)
def cl_first(r, kind):   # cl: "file(line): error C2724: text"
    l = next((l for l in (r.stdout + r.stderr).splitlines() if f': {kind} C' in l), '')
    return l[l.index(f'{kind} C'):] if l else f'(no {kind})'
def clang_first(r, kind):   # clang++: "file:line:col: error: text"
    l = next((l for l in (r.stdout + r.stderr).splitlines() if f': {kind}: ' in l), '')
    return l.split(f': {kind}: ', 1)[1] if l else f'(no {kind})'
def write(name, text): (T / name).write_text(text, encoding='utf-8'); return str(T / name)

say('cl: ' + run(['cl']).stderr.splitlines()[0])
say('clang++: ' + run(['clang++', '--version']).stdout.splitlines()[0])
say('Vulkan headers: ' + SDK + '\\Include')

# Step 8: each definition of the answer's ApiVersion.hpp with one mistake; the first error of each compiler.
API = (L / 'answer' / 'include' / 'Devices' / 'ApiVersion.hpp').read_text(encoding='utf-8')
def variant(title, old, new):
    assert API.count(old) == 1, title
    (T / 'inc' / 'Devices').mkdir(parents=True, exist_ok=True)
    (T / 'inc' / 'Devices' / 'ApiVersion.hpp').write_text(API.replace(old, new), encoding='utf-8')
    v = write('v.cpp', '#include <cstdint>\n#include <compare>\n#include <Devices/ApiVersion.hpp>\n')
    say(); say(f'== Step 8: {title}')
    say('  cl:      ' + cl_first(run(['cl'] + FLAGS + INC + ['/Zs', v]), 'error'))
    say('  clang++: ' + clang_first(run(['clang++', '-std=c++20', '-fsyntax-only', '-I', str(T / 'inc'), '-I', str(C / 'frg' / 'include'),
                                         '-I', SDK + '\\Include', v]), 'error'))
variant('static written again on FromPacked', '\nconstexpr ApiVersion ApiVersion::FromPacked', '\nstatic constexpr ApiVersion ApiVersion::FromPacked')
variant('constexpr left out of WithoutPatch', '\nconstexpr ApiVersion ApiVersion::WithoutPatch', '\nApiVersion ApiVersion::WithoutPatch')
variant('noexcept left out of WithoutPatch', 'ApiVersion::WithoutPatch() const noexcept', 'ApiVersion::WithoutPatch() const')
shutil.rmtree(T / 'inc')

# Step 5: a member function declared after FRG_LOG_CATEGORY, before any public:, then called from outside.
p = write('p.cpp', '#include <string_view>\n#include <Core/Macros.hpp>   // the engine\'s macros: frg/src/Core/Macros.hpp\n'
          'class Widget final\n{\n    FRG_LOG_CATEGORY(Widget)\n    void Draw() {}\n};\nint main() { Widget w; w.Draw(); }\n')
say(); say('== Step 5: a member function after FRG_LOG_CATEGORY')
say('  cl:      ' + cl_first(run(['cl'] + FLAGS + INC + ['/I', str(C / 'frg' / 'src'), '/Zs', p]), 'error'))

# Step 11: a switch over an enum class that names two of its three values, with no default.
s = write('s.cpp', 'enum class E { A, B, C };\n'
          'const char* Name(E e) { switch (e) { case E::A: return "A"; case E::B: return "B"; } return "?"; }\n')
say(); say('== Step 11: a switch with a value not named and no default')
say('  clang++, no flags:      ' + clang_first(run(['clang++', '-std=c++20', '-fsyntax-only', s]), 'warning'))
say('  cl /W3 (TestEngine):    ' + cl_first(run(['cl'] + FLAGS + ['/Zs', s]), 'warning'))
say('  cl /W4:                 ' + cl_first(run(['cl'] + [f for f in FLAGS if f != '/W3'] + ['/W4', '/Zs', s]), 'warning'))
say('  cl /W3 /w34062:         ' + cl_first(run(['cl'] + FLAGS + ['/w34062', '/Zs', s]), 'warning'))

# Step 15: std::to_chars with no precision. Step 13: whether the C runtime buffers stderr, written to a file.
t = write('t.cpp', r'''#include <charconv>
#include <cstdio>
#include <string>
#include <io.h>
#include <sys/stat.h>
template <class T> std::string S(T v) { char b[64]; return std::string(b, std::to_chars(b, b + sizeof b, v).ptr); }
int main()
{
    std::printf("  0.1f as float \"%s\", as double \"%s\"; 0.5f as float \"%s\", as double \"%s\"; 3.0 \"%s\"; 0.1 \"%s\"\n",
                S(0.1f).c_str(), S(double(0.1f)).c_str(), S(0.5f).c_str(), S(double(0.5f)).c_str(), S(3.0).c_str(), S(0.1).c_str());
    std::fputs("x", stderr);   // no newline, no flush: a buffered stream would still hold it
    struct _stat64 st{};
    _fstat64(_fileno(stderr), &st);
    std::printf("  stderr (to a file): bytes already in the file after fputs(\"x\"), before any flush: %lld\n", (long long)st.st_size);
}
''')
say(); say('== Steps 13 and 15: to_chars, and stderr')
r = run(['cl'] + FLAGS + [t, '/Fe:' + str(T / 't.exe')]); assert r.returncode == 0, r.stdout
with open(T / 'err.txt', 'w') as err:
    r = subprocess.run([str(T / 't.exe')], cwd=T, stdout=subprocess.PIPE, stderr=err, text=True)
say(r.stdout.rstrip())

# Step 15: one folder's path built two ways, written with string() and with generic_string().
pa = write('pa.cpp', r'''#include <cstdio>
#include <filesystem>
int main()
{
    const std::filesystem::path a("apps/demo"), b = std::filesystem::path("apps") / "demo";
    std::printf("  path(\"apps/demo\") and path(\"apps\") / \"demo\": string() \"%s\" and \"%s\"; generic_string() \"%s\" and \"%s\"\n",
                a.string().c_str(), b.string().c_str(), a.generic_string().c_str(), b.generic_string().c_str());
}
''')
say(); say('== Step 15: a path, string() and generic_string()')
r = run(['cl'] + FLAGS + [pa, '/Fe:' + str(T / 'pa.exe')]); assert r.returncode == 0, r.stdout
say(run([str(T / 'pa.exe')]).stdout.rstrip())

# Steps 14 and 18: the answer's three .cpp files, built as TestEngine.bat builds them (objects only).
say(); say('== Steps 14 and 18: the answer built with cl, TestEngine.bat\'s flags (/W3), to object files')
ANS_INC = ['/I', str(L / 'answer' / 'include'), '/I', str(C / 'frg' / 'include'), '/I', SDK + '\\Include']
for f in ('Core/Log.cpp', 'Devices/Extensions.cpp', 'Devices/Instance.cpp'):
    d = f.split('/')[0]
    obj = T / (Path(f).stem + '.obj')
    r = run(['cl'] + FLAGS + ANS_INC + ['/I', str(C / 'frg' / 'src' / d), '/I', str(C / 'frg' / 'src'), '/c',
             str(L / 'answer' / 'src' / f), '/Fo:' + str(obj)])
    said = r.stdout + r.stderr
    say(f'  {f}: exit {r.returncode}, {len(re.findall(r": warning C", said))} warnings, {len(re.findall(r": error C", said))} errors')

# The Windows branches, run: Step 14's localtime_s and Step 18's IsDebuggerPresent and __debugbreak.
w = write('w.cpp', r'''#include <Core/Log.hpp>
#include <cstdio>
#include <cstring>
#define NOMINMAX
#include <windows.h>
using namespace FRG::Core;
static unsigned MsOfDay(const SYSTEMTIME& s) { return ((s.wHour * 60u + s.wMinute) * 60u + s.wSecond) * 1000u + s.wMilliseconds; }
static void Hms(unsigned ms, char* out) { std::snprintf(out, 16, "%02u:%02u:%02u.%03u", ms / 3600000u, ms / 60000u % 60u, ms / 1000u % 60u, ms % 1000u); }
int main(int argc, char** argv)
{
    if (argc > 1 && std::strcmp(argv[1], "assert") == 0)
    {
        AssertionFailed("index < count", "bindless index past the end");   // no handler installed
        std::printf("AssertionFailed returned\n");
        return 0;
    }
    auto memory = std::make_shared<MemorySink>();
    Log::Reset();
    Log::AddSink(memory);
    SYSTEMTIME before, after, utc;
    GetLocalTime(&before);
    LogInfo() << "now" << End();
    GetLocalTime(&after);
    GetSystemTime(&utc);
    char a[16], b[16], m[16], u[16];
    Hms(MsOfDay(before), a); Hms(memory->Records().at(0).millisecondsOfDay, m); Hms(MsOfDay(after), b); Hms(MsOfDay(utc), u);
    const long diff = long(memory->Records().at(0).millisecondsOfDay) - long(MsOfDay(before));
    std::printf("  a live message's time %s; GetLocalTime just before %s, just after %s; record minus before: %ld ms; UTC now %s\n",
                m, a, b, diff, u);
    std::printf("  the record's file, as std::source_location gave it (cl, a full path given on its command line): %s\n",
                memory->Records().at(0).file.c_str());
}
''')
d = write('d.cpp', r'''#define NOMINMAX
#include <windows.h>
#include <cstdio>
#include <string>
// A minimal debugger: starts argv[1] with "assert", and reports each breakpoint and how the program ended.
int main(int, char** argv)
{
    std::string cmd = std::string("\"") + argv[1] + "\" assert";
    STARTUPINFOA si{sizeof si};
    PROCESS_INFORMATION pi{};
    if (!CreateProcessA(nullptr, cmd.data(), nullptr, nullptr, TRUE, DEBUG_ONLY_THIS_PROCESS, nullptr, nullptr, &si, &pi))
        return 1;
    int breakpoints = 0;
    for (;;)
    {
        DEBUG_EVENT e{};
        WaitForDebugEvent(&e, INFINITE);
        DWORD how = DBG_CONTINUE;
        if (e.dwDebugEventCode == CREATE_PROCESS_DEBUG_EVENT && e.u.CreateProcessInfo.hFile) CloseHandle(e.u.CreateProcessInfo.hFile);
        if (e.dwDebugEventCode == LOAD_DLL_DEBUG_EVENT && e.u.LoadDll.hFile) CloseHandle(e.u.LoadDll.hFile);
        if (e.dwDebugEventCode == EXCEPTION_DEBUG_EVENT)
        {
            const DWORD code = e.u.Exception.ExceptionRecord.ExceptionCode;
            if (code == EXCEPTION_BREAKPOINT && ++breakpoints == 2)
            {
                std::printf("  breakpoint 2 (exception 0x%08lX), the first after the loader's own: the program stopped in the debugger\n", code);
                std::fflush(stdout);
                TerminateProcess(pi.hProcess, 99);   // the measurement is done: end it as a person would, from the debugger
            }
            else if (code != EXCEPTION_BREAKPOINT)
            {
                std::printf("  exception 0x%08lX\n", code);
                how = DBG_EXCEPTION_NOT_HANDLED;
            }
        }
        if (e.dwDebugEventCode == EXIT_PROCESS_DEBUG_EVENT)
        {
            std::printf("  the program ended, exit code %lu; breakpoints seen: %d\n", e.u.ExitProcess.dwExitCode, breakpoints);
            ContinueDebugEvent(e.dwProcessId, e.dwThreadId, how);
            return 0;
        }
        ContinueDebugEvent(e.dwProcessId, e.dwThreadId, how);
    }
}
''')
r = run(['cl'] + FLAGS + ANS_INC + [w, str(T / 'Log.obj'), '/Fe:' + str(T / 'w.exe')]); assert r.returncode == 0, r.stdout
r = run(['cl'] + FLAGS + [d, '/Fe:' + str(T / 'd.exe')]); assert r.returncode == 0, r.stdout
say(); say('== Step 14: the Windows branch of the time (localtime_s), run')
say("  Windows' own time zone:")
say(run([str(T / 'w.exe')]).stdout.rstrip())
say('  TZ=PST8PDT, a time zone for the C runtime alone (localtime_s reads TZ; GetLocalTime does not):')
say(run([str(T / 'w.exe')], env={**os.environ, 'TZ': 'PST8PDT'}).stdout.rstrip())
say(); say('== Step 18: AssertionFailed with no handler and no debugger, run (standard error, then the exit code)')
r = run([str(T / 'w.exe'), 'assert'], timeout=120)
say('  stderr: ' + r.stderr.strip())
say('  stdout: ' + (r.stdout.strip() or '(nothing)'))
say(f'  exit code: {r.returncode} (0x{r.returncode & 0xFFFFFFFF:08X})')
a = write('a.cpp', '#include <cstdlib>\nint main() { std::abort(); }\n')
r = run(['cl'] + FLAGS + [a, '/Fe:' + str(T / 'a.exe')]); assert r.returncode == 0, r.stdout
r = run([str(T / 'a.exe')], timeout=120)
say(f'  for comparison, a program that only calls std::abort(): exit code {r.returncode} (0x{r.returncode & 0xFFFFFFFF:08X})')
say(); say('== Step 18: the same under a debugger (IsDebuggerPresent, then __debugbreak), run')
r = run([str(T / 'd.exe'), str(T / 'w.exe')], timeout=120)
say('  stderr: ' + r.stderr.strip())
say(r.stdout.rstrip())

OUT.write_text('\n'.join(lines) + '\n', encoding='utf-8')
print('\n'.join(lines))
shutil.rmtree(T, ignore_errors=True)
