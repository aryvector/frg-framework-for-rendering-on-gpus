"""Lesson 23's measurements: measure23.cpp (its header says what it measures) built against the reference engine with
TestEngine.bat's flags (cl /std:c++20 /EHsc /Zi /W3 /bigobj, shaderc from the Vulkan SDK), the tests' TestMain.cpp and
TestCraft.cpp beside it, then run; only its own lines are kept (those starting "==" or two spaces, without the test
framework's "ok" and "N of M" lines).
    python make.py <course folder> > make.out      (in a prompt where cl runs: a Developer Command Prompt for VS)
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (its loader, shaderc and
validation layer 1.4.357) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, the only Vulkan device.
It reads the maintainer's reference engine, so it does not ship (renders/.noship); make.out ships."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path
from frgpaths import REF_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

C = Path(sys.argv[1]); R = Path(__file__).resolve().parent; H = Path(f'{REF_DIR}/engine_reference')
SDK = os.environ['VULKAN_SDK']
FLAGS = ['/nologo', '/std:c++20', '/EHsc', '/Zi', '/W3', '/bigobj', '/D_CRT_SECURE_NO_WARNINGS', '/wd5046',
         '/external:I', 'third_party', '/external:W0', '/DFRG_HAS_SHADERC=1']      # TestEngine.bat's
T = Path(tempfile.mkdtemp(prefix='make23-')); W = T / 'frg'    # built in a copy laid out as the course: nothing is written in it
for d in ('include', 'tests', 'third_party', 'src'):              # src: its headers, which ../src/... includes name
    shutil.copytree(C / 'frg' / d, W / d, ignore=shutil.ignore_patterns('*.cpp') if d == 'src' else None)
shutil.copytree(C / 'tools' / 'course', T / 'tools' / 'course')   # TestMain.cpp's ../../tools/course/Progress.hpp
shutil.copytree(H / 'include', W / 'include', dirs_exist_ok=True)       # the reference's headers, its templates written in
shutil.copy(H / 'refimpl.cpp', W / 'refimpl.cpp')
r = subprocess.run(['cl'] + FLAGS + ['/I', 'include', '/I', 'third_party', '/I', 'tests', '/I', SDK + '\\Include',
                    'tests/TestMain.cpp', 'tests/TestCraft.cpp',
                    str(R / 'measure23.cpp'), 'refimpl.cpp',
                    f'/Fe:{W / "m.exe"}', f'/Fo:{W}\\', f'/Fd:{W}\\', '/link', '/LIBPATH:' + SDK + '\\Lib', 'vulkan-1.lib',
                    'shaderc_shared.lib'], cwd=W, capture_output=True, text=True, errors='replace')
if r.returncode:
    print('measure23.cpp did not build:'); print('\n'.join(l for l in r.stdout.splitlines() if 'error' in l)[:3000]); sys.exit(1)
run = subprocess.run([str(W / 'm.exe'), '-r=plain'], cwd=W, capture_output=True, text=True, errors='replace',
                     env={**os.environ, 'FRG_NO_RECORD': '1'})
for line in (run.stdout + run.stderr).splitlines():
    if re.match(r'^(==|  )', line) and not re.match(r'^  (ok|[0-9]+ of)', line): print(line)
shutil.rmtree(T, ignore_errors=True)
