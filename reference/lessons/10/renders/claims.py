"""Lesson 10's claims that need a link, a run or a compiler option, not only a compile. Measured on Windows 11 with
MSVC 19.51 (Visual Studio 2026 Build Tools) and the Vulkan SDK 1.4.357's headers.
    python claims.py <your course folder> > claims.out      (in a shell where cl runs: a VS Developer prompt)
  Step 12: a full specialisation's member defined in a header without inline, included by two .cpp files: the link.
  Steps 13, 14 and 35: std::get of the alternative a variant does not hold, in a plain program and inside a doctest
    test (the tests' library, frg/third_party/doctest.h).
  Step 15: a switch with a case forgotten and no default, at TestEngine.bat's /W3, at /W4, and with /w14062.
  Step 24: a messenger callback declared without VKAPI_ATTR and VKAPI_CALL, given to Vulkan's function-pointer type,
    compiled for x64 and for 32-bit x86 (the x86 cl beside the x64 one).
  Step 8 (a Deeper box): the bytes argv holds for two arguments, é.png and a name in Japanese, started directly and from
    a Command Prompt after chcp 65001, with the code pages the program sees.
  Going deeper: a [[nodiscard]] function's result ignored, at /W3.
  Step 20: what getenv gives for FRG_TEST_FRAMES handed down set but empty by a parent, after a Command Prompt's
    `set FRG_TEST_FRAMES=`, and after _putenv_s("FRG_TEST_FRAMES", "") (how the tests set a variable).
Compiled with TestEngine.bat's flags (/nologo /std:c++20 /EHsc /W3 /bigobj /D_CRT_SECURE_NO_WARNINGS /wd5046); reads
only the course's frg/third_party and the SDK, so it runs in the learner's copy too."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path
C = Path(sys.argv[1]); SDK = os.environ['VULKAN_SDK']
W = Path(tempfile.mkdtemp(prefix='claims10-'))
FLAGS = ['/nologo', '/std:c++20', '/EHsc', '/W3', '/bigobj', '/D_CRT_SECURE_NO_WARNINGS', '/wd5046']
def run(cmd):
    return subprocess.run(cmd, cwd=W, capture_output=True, text=True, errors='replace')
def lines(r, pattern):   # the lines that match, without W's folder
    return [l.strip().replace(str(W) + '\\', '') for l in (r.stdout + r.stderr).splitlines() if re.search(pattern, l)]

print(run(['cl']).stderr.splitlines()[0])

(W / 'R.hpp').write_text('template <typename T> struct R { bool HasValue() const noexcept; };\n'
                         'template <> struct R<void> { bool HasValue() const noexcept; };\n'
                         'bool R<void>::HasValue() const noexcept { return true; }      // no inline\n')
(W / 'a.cpp').write_text('#include "R.hpp"\nbool A() { return R<void>{}.HasValue(); }\n')
(W / 'b.cpp').write_text('#include "R.hpp"\nbool A();\nint main() { return R<void>{}.HasValue() && A() ? 0 : 1; }\n')
print('== Step 12: a member of R<void> defined in a header without inline, included by two files')
r = run(['cl'] + FLAGS + ['a.cpp', 'b.cpp', '/Fe:ab.exe'])
for l in lines(r, r'error LNK|fatal error'): print(l)
print(f'exit of the build: {r.returncode}')
(W / 'R.hpp').write_text((W / 'R.hpp').read_text().replace('\nbool R<void>', '\ninline bool R<void>'))
r = run(['cl'] + FLAGS + ['a.cpp', 'b.cpp', '/Fe:ab.exe'])
print(f'== the same with inline: exit of the build {r.returncode}')

(W / 'v.cpp').write_text('#include <variant>\n#include <cstdio>\n'
                         'int main() { std::variant<int, double> v{1.5}; std::printf("%d\\n", std::get<int>(v)); return 0; }\n')
print('== Steps 13, 14, 35: std::get of the alternative not held, in a plain program')
r = run(['cl'] + FLAGS + ['v.cpp', '/Fe:v.exe'])
if r.returncode: print(r.stdout); sys.exit(1)
r = run([str(W / 'v.exe')])
print(f'exit {r.returncode} (0x{r.returncode & 0xFFFFFFFF:08X}); what it printed: {(r.stdout + r.stderr).strip()!r}')

(W / 'd.cpp').write_text('#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN\n#include <doctest.h>\n#include <variant>\n'
                         'TEST_CASE("reads the value it does not hold") { std::variant<int, double> v{1.5}; CHECK(std::get<int>(v) == 1); }\n'
                         'TEST_CASE("the next test still runs") { CHECK(1 == 1); }\n')
print('== the same inside a doctest test: the test fails, and the run goes on')
r = run(['cl'] + FLAGS + ['/external:I', str(C / 'frg' / 'third_party'), '/external:W0', '/I', str(C / 'frg' / 'third_party'),
         'd.cpp', '/Fe:d.exe'])
if r.returncode: print(r.stdout); sys.exit(1)
r = run([str(W / 'd.exe')])
print(f'exit {r.returncode}')
for l in lines(r, r'THREW exception|test cases:'): print(re.sub(r'\x1b\[[0-9;]*m', '', l))

(W / 's.cpp').write_text('enum class E { A, B };\nconst char* N(E e) { switch (e) { case E::A: return "A"; } return "Unknown"; }\n')
print('== Step 15: a switch with E::B forgotten and no default')
for level, extra in (("/W3", []), ("/W4", ["/W4"]), ("/W3 /w14062", ["/w14062"])):
    r = run(['cl'] + FLAGS + extra + ['/c', 's.cpp'])
    said = lines(r, r'warning C\d')
    print(f"{level}: " + (' | '.join(said) if said else 'no warning'))

(W / 'cb.cpp').write_text('#include <vulkan/vulkan.h>\n'
                          'static VkBool32 Plain(VkDebugUtilsMessageSeverityFlagBitsEXT, VkDebugUtilsMessageTypeFlagsEXT,\n'
                          '                      const VkDebugUtilsMessengerCallbackDataEXT*, void*) { return VK_FALSE; }\n'
                          'PFN_vkDebugUtilsMessengerCallbackEXT f = Plain;\n')
print('== Step 24: a callback without VKAPI_ATTR and VKAPI_CALL, as a PFN_vkDebugUtilsMessengerCallbackEXT')
x86 = str(Path(shutil.which('cl')).parent.parent / 'x86' / 'cl.exe')
for label, compiler in (('x64', 'cl'), ('x86 (32-bit)', x86)):
    r = run([compiler] + FLAGS + ['/I', SDK + '\\Include', '/c', 'cb.cpp'])
    said = lines(r, r'error C\d')
    print(f'{label}: exit {r.returncode}' + ('; ' + ' | '.join(said) if said else ''))

(W / 'argv.cpp').write_text('#include <windows.h>\n#include <cstdio>\nint main(int argc, char** argv)\n{\n'
                            '    std::printf("GetACP %u, GetConsoleCP %u; ", GetACP(), GetConsoleCP());\n'
                            '    for (int i = 1; i < argc; ++i)\n    {\n        std::printf("argv[%d]:", i);\n'
                            '        for (const unsigned char* p = reinterpret_cast<const unsigned char*>(argv[i]); *p; ++p) std::printf(" %02X", *p);\n'
                            '        std::printf(i + 1 < argc ? "; " : "\\n");\n    }\n}\n')
print('== Step 8: argv for \u00e9.png and \u65e5\u672c.png (UTF-8: ' +
      '; '.join(a.encode('utf-8').hex(' ').upper() for a in ('\u00e9.png', '\u65e5\u672c.png')) + ')')
r = run(['cl'] + FLAGS + ['argv.cpp', '/Fe:argv.exe'])
if r.returncode: print(r.stdout); sys.exit(1)
r = run([str(W / 'argv.exe'), '\u00e9.png', '\u65e5\u672c.png'])
print('started directly: ' + r.stdout.strip())
r = subprocess.run('cmd /c "chcp 65001 >nul & argv.exe \u00e9.png \u65e5\u672c.png"', cwd=W, capture_output=True, text=True,
                   encoding='utf-8', env={k: v for k, v in os.environ.items() if k.lower() != 'nodefaultcurrentdirectoryinexepath'})
print('from a Command Prompt after chcp 65001: ' + r.stdout.strip())

(W / 'nd.cpp').write_text('[[nodiscard]] int Make() { return 1; }\nvoid f() { Make(); }\n')
print('== Going deeper: a [[nodiscard]] result ignored')
r = run(['cl'] + FLAGS + ['/c', 'nd.cpp'])
said = lines(r, r'warning C\d')
print(f'/W3: exit {r.returncode}; ' + (' | '.join(said) if said else 'no warning'))

(W / 'env.cpp').write_text('#include <cstdio>\n#include <cstdlib>\n'
                           'static const char* Say(const char* v) { return v ? (*v ? v : "set, but empty") : "not set"; }\n'
                           'int main()\n{\n    std::printf("getenv: %s; ", Say(std::getenv("FRG_TEST_FRAMES")));\n'
                           '    _putenv_s("FRG_TEST_FRAMES", "");\n'
                           '    std::printf("after _putenv_s(\\"FRG_TEST_FRAMES\\", \\"\\"): %s\\n", Say(std::getenv("FRG_TEST_FRAMES")));\n}\n')
print('== Step 20: FRG_TEST_FRAMES set but empty')
r = run(['cl'] + FLAGS + ['env.cpp', '/Fe:env.exe'])
if r.returncode: print(r.stdout); sys.exit(1)
plain = {k: v for k, v in os.environ.items() if k.upper() != 'FRG_TEST_FRAMES' and k.lower() != 'nodefaultcurrentdirectoryinexepath'}
r = subprocess.run([str(W / 'env.exe')], cwd=W, capture_output=True, text=True, env={**plain, 'FRG_TEST_FRAMES': ''})
print('handed down set but empty by its parent: ' + r.stdout.strip())
r = subprocess.run('cmd /c "set FRG_TEST_FRAMES=12& set FRG_TEST_FRAMES=& env.exe"', cwd=W, capture_output=True, text=True, env=plain)
print('from a Command Prompt after set FRG_TEST_FRAMES=12, then set FRG_TEST_FRAMES=: ' + r.stdout.strip())
shutil.rmtree(W, ignore_errors=True)
