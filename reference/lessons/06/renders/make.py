"""Lesson 06's four measurements, made on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK
1.4.357 (headers, loader, validation layer) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`.
    python3 make.py course > make.out 2>&1      (in a shell where cl runs: a VS Developer prompt)
  chain.cpp, Step 6: VkPhysicalDeviceVulkan13Features with VkPhysicalDeviceMaintenance4Features in one chain
    (VUID-VkDeviceCreateInfo-pNext-06532), plain Vulkan, on the machine's first GPU, through a messenger that returns
    VK_FALSE. Built with cl and TestEngine.bat's flags.
  asan.cpp, Step 17 (a By-hand answer): MakeStructures given an offset past its structure's end, built with cl's
    AddressSanitizer (/fsanitize=address, as `TestEngine.bat 6 sanitize` builds) twice: from the answer as it is (type
    and offset both checked), and with the offset check taken out (only the type checked). Of AddressSanitizer's report
    only the lines that say what happened are kept (its addresses, its process number and its folders differ every run).
  warn, Step 7: what a learner's `TestEngine.bat 6` build writes to build\\build.log, and what it prints, at Steps 0
    (nothing of Lesson 06 written), 8 (Flags' four questions) and 9 (Flags' operators too): a copy of the course's frg\\
    with Lessons 01 and 05 done as their answers do them, and Flags.hpp as the learner has it at that step.
  loop, Step 14 (a nudge): `i >= 0` on a size_t, compiled with cl at /W3 (TestEngine.bat's level), /W4, /Wall, and /W3
    with warning C4296 turned on (/w14296).
It reads the maintainer's answers (lessons/01, 05 and 06/answer), so it does not ship (renders/.noship); make.out ships."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path
C = Path(sys.argv[1]); HERE = Path(__file__).resolve().parent; L = HERE.parent.parent
SDK = os.environ['VULKAN_SDK']
W = Path(tempfile.mkdtemp(prefix='make06-'))
FLAGS = ['/nologo', '/std:c++20', '/EHsc', '/Zi', '/W3', '/bigobj', '/D_CRT_SECURE_NO_WARNINGS', '/wd5046']   # TestEngine.bat's
def run(cmd, **kw):
    return subprocess.run(cmd, cwd=W, capture_output=True, text=True, errors='replace', **kw)
def out(r): return (r.stdout + r.stderr).strip()

print(run(['cl']).stderr.splitlines()[0])

print('== chain.cpp')
r = run(['cl'] + FLAGS + ['/I', SDK + '\\Include', str(HERE / 'chain.cpp'), '/Fe:' + str(W / 'chain.exe'),
         '/link', '/LIBPATH:' + SDK + '\\Lib', 'vulkan-1.lib'])
if r.returncode: print(out(r)); sys.exit(1)
r = run([str(W / 'chain.exe')]); print(r.stdout.rstrip()); print(f'exit {r.returncode}')

ANSWER = (L / '06' / 'answer' / 'src' / 'Devices' / 'DeviceFeatureSet.cpp').read_text(encoding='utf-8')
CHECK = 'if (s == nullptr || FindFeatureMember(*s, r.offset) == nullptr)'
(W / 'answer.cpp').write_text(ANSWER, encoding='utf-8')
(W / 'typeonly.cpp').write_text(ANSWER.replace(CHECK, 'if (s == nullptr)'), encoding='utf-8')
print(f'== asan.cpp: lines changed for the type-only build: {ANSWER.count(CHECK)}')
KEEP = re.compile(r'^sizeof|^structures made|ERROR: AddressSanitizer|^WRITE of size|located .* bytes (after|before)|^ *#[01] ')
for v in ('answer', 'typeonly'):
    print(f'== asan.cpp with the {v} MakeStructures')
    r = run(['cl'] + FLAGS + ['/fsanitize=address', '/I', SDK + '\\Include', '/I', str(C / 'frg' / 'include'),
             '/I', str(C / 'frg' / 'src' / 'Devices'), str(W / f'{v}.cpp'), str(HERE / 'asan.cpp'), '/Fe:' + str(W / f'{v}.exe')])
    if r.returncode: print(out(r)); sys.exit(1)
    r = run([str(W / f'{v}.exe')])
    for line in out(r).splitlines():
        if KEEP.search(line):
            line = re.sub(r'==\d+==', '==PID==', line); line = re.sub(r'0x[0-9a-fA-F]+', '0x...', line)
            print(re.sub(r'[A-Za-z]:\\.*\\', '', line))   # folders off: the file name and line stay
    print(f'exit {r.returncode}')

print('== warn: a learner\'s TestEngine.bat 6 at Steps 0, 8 and 9 (Lessons 01 and 05 done as their answers)')
F = W / 'course'
shutil.copytree(C / 'frg', F / 'frg', ignore=shutil.ignore_patterns('build'))
for d in ('lessons', 'apps', 'progress'): (F / d).mkdir()
shutil.copytree(C / 'tools' / 'course', F / 'tools' / 'course')
for f in (C / 'lessons').glob('*.html'): (F / 'lessons' / f.name).touch()
MARK = '// YOUR IMPLEMENTATION GOES HERE.\n'
def blocks(text, upto=99):   # the answer's code, every //@@ step block up to step `upto`
    return ''.join(b for n, b in re.findall(r'//@@ step (\d+)\n(.*?)//@@ end\n', text, re.S) if int(n) <= upto)
def place(rel, answer, upto=99):   # the shipped header with the answer's blocks below its marker, as the learner writes them
    stub = (C / 'frg' / 'include' / rel).read_text(encoding='utf-8')
    assert stub.count(MARK) == 1, rel
    (F / 'frg' / 'include' / rel).write_text(stub.replace(MARK, MARK + '\n' + blocks(answer, upto)), encoding='utf-8')
place('Core/UniqueHandle.hpp', (L / '01' / 'answer' / 'include' / 'Core' / 'UniqueHandle.hpp').read_text(encoding='utf-8'))
place('Devices/ApiVersion.hpp', (L / '05' / 'answer' / 'include' / 'Devices' / 'ApiVersion.hpp').read_text(encoding='utf-8'))
for f in (L / '05' / 'answer' / 'src').rglob('*.cpp'): shutil.copy(f, F / 'frg' / 'src' / f.relative_to(L / '05' / 'answer' / 'src'))
FLAGS_ANSWER = (L / '06' / 'answer' / 'include' / 'Core' / 'Flags.hpp').read_text(encoding='utf-8')
# As from a Windows prompt: Git's Unix folders off PATH, or `find` and `sort` in the .bat resolve to the Unix tools.
PATH = [p for p in os.environ['PATH'].split(os.pathsep)
        if not any(s in p.lower().replace('\\', '/') + '/' for s in ('/git/usr/', '/git/mingw64/', '/git/bin/'))]
env = {**os.environ, 'PATH': os.pathsep.join(PATH), 'FRG_NO_RECORD': '1'}
for step in (0, 8, 9):
    place('Core/Flags.hpp', FLAGS_ANSWER, step)
    r = subprocess.run(['cmd', '/c', str(F / 'frg' / 'TestEngine.bat'), '6'], cwd=F / 'frg', capture_output=True, text=True,
                       errors='replace', env=env)
    lines = r.stdout.splitlines()
    passing = next((l.strip() for l in lines if re.match(r'^\s+\d+ of \d+ passing', l)), 'NO COUNT')
    printed = [l.strip() for l in lines if re.search(r'warning', l, re.I)]
    log = (F / 'frg' / 'build' / 'build.log').read_text(errors='replace').splitlines()
    warns = sorted({re.sub(r'^.*[\\/]frg[\\/]', '', l.strip()) for l in log if re.search(r'warning(?: C\d|:)', l)})
    print(f'-- Step {step}: TestEngine.bat 6 prints "{passing}"; lines with "warning" it prints: {len(printed)}')
    for l in printed: print('   printed: ' + l)
    print(f'   build\\build.log: {len(warns)} different warning lines')
    for l in warns: print('   ' + l)
print('== loop: a size_t counted down with i >= 0')
(W / 'loop.cpp').write_text('#include <cstddef>\nint f(std::size_t n) { int k = 0; for (std::size_t i = n - 1; i >= 0; --i) '
                            '{ if (++k > 3) break; } return k; }\n')
for level in (['/W3'], ['/W4'], ['/Wall'], ['/W3', '/w14296']):
    r = run(['cl', '/nologo', '/std:c++20', '/EHsc'] + level + ['/c', 'loop.cpp'])
    said = [l for l in out(r).splitlines() if re.search(r'loop\.cpp(\(|:\d+:\d+: warning)', l)]
    print(f'-- {" ".join(level)}: ' + (' | '.join(said) if said else 'no diagnostic'))
shutil.rmtree(W, ignore_errors=True)
