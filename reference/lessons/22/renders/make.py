"""Lesson 22's measurements, made on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357
(headers, loader, validation layer 1.4.357, shaderc) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`.
    python make.py <course folder> > make.out      (in a prompt where cl runs: a Developer Command Prompt for VS)
measure22.cpp (its header says what it measures) built with cl and TestEngine.bat's flags against the reference engine
and the course's test framework (frg/tests: TestMain.cpp, TestCraft.cpp), then run; only its own lines are kept (those
starting "==" or two spaces), not the framework's summary.
It reads the maintainer's reference engine, so it does not ship (renders/.noship); make.out ships."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path
from frgpaths import REF_DIR   # the repo's folders (maintainer/tools/frgpaths.py)
C = Path(sys.argv[1]); R = Path(__file__).resolve().parent; H = Path(f'{REF_DIR}/engine_reference')
SDK = os.environ['VULKAN_SDK']
W = Path(tempfile.mkdtemp(prefix='make22-'))
FLAGS = ['/nologo', '/std:c++20', '/EHsc', '/W3', '/bigobj', '/D_CRT_SECURE_NO_WARNINGS', '/wd5046',   # TestEngine.bat's
         '/external:I', str(C / 'frg' / 'third_party'), '/external:W0', '/DFRG_HAS_SHADERC=1']

shutil.copytree(C / 'frg' / 'include', W / 'include')
shutil.copytree(H / 'include', W / 'include', dirs_exist_ok=True)       # the reference's headers, its templates written in
shutil.copy(H / 'refimpl.cpp', W / 'refimpl.cpp')
T = C / 'frg' / 'tests'
INC = ['/I', str(W / 'include'), '/I', str(C / 'frg' / 'third_party'), '/I', str(T), '/I', SDK + '\\Include']
r = subprocess.run(['cl'] + FLAGS + INC + [str(T / 'TestMain.cpp'), str(T / 'TestCraft.cpp'), str(R / 'measure22.cpp'),
                    'refimpl.cpp', '/Fe:m.exe', '/link', '/LIBPATH:' + SDK + '\\Lib', 'vulkan-1.lib', 'shaderc_shared.lib'],
                   cwd=W, capture_output=True, text=True, errors='replace')
if r.returncode:
    print('measure22.cpp did not build:'); print('\n'.join(l for l in r.stdout.splitlines() if 'error' in l)[:3000]); sys.exit(1)
env = {**os.environ, 'FRG_NO_RECORD': '1', 'PATH': SDK + '\\Bin' + os.pathsep + os.environ['PATH']}   # shaderc_shared.dll
run = subprocess.run([str(W / 'm.exe'), '-r=plain'], cwd=W, capture_output=True, text=True, errors='replace', env=env)
for line in (run.stdout + run.stderr).splitlines():
    if re.match(r'^(==|  )', line) and not re.match(r'^  (ok|[0-9]+ of)', line): print(line)
shutil.rmtree(W, ignore_errors=True)
